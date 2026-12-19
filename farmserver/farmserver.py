"""Farmserver TCP gateway, based on the group's supplied Farm_Server_For_STM32_SmartFarm_IoT.

The firmware protocol uses FARM CONNECT and fixed 17-byte little-endian packets.
Run on a trusted LAN only; a TCP send is not confirmation that the pump actuated.
"""
import json
import logging
import math
import os
import queue
import socket
import socketserver
import struct
import threading
import time
from dataclasses import dataclass
from urllib.request import Request, urlopen

LOG = logging.getLogger('farmserver')
PACKET = struct.Struct('<IfffB')
PACKET_SIZE = PACKET.size
HANDSHAKE = b'FARM CONNECT'
COMMANDS = (b'START PUMP', b'STOP PUMP', b'FETCH')


@dataclass(frozen=True)
class SensorData:
    temperature: float
    humidity: float
    moisture: float
    status: str
    pump: str

    @classmethod
    def from_binary(cls, data):
        status, temp, hum, moist, pump = PACKET.unpack(data)
        if status not in range(4) or pump not in (0, 1):
            raise ValueError('Invalid controller status')
        if not all(math.isfinite(v) for v in (temp, hum, moist)):
            raise ValueError('Non-finite sensor data')
        return cls(round(temp, 2), round(hum, 2), round(moist, 2),
                   ('IDLE', 'PROCESSING', 'SUCCESS', 'ERROR')[status],
                   'ON' if pump else 'OFF')

    def to_dict(self):
        return {'temperature': self.temperature, 'humidity': self.humidity,
                'moisture': self.moisture, 'status': self.status, 'pump': self.pump}


class Gateway:
    def __init__(self, web_api_url, operation_timeout=15):
        self.web_api_url = web_api_url
        self.operation_timeout = operation_timeout
        self.lock = threading.Lock()
        self.controller = None
        self.pending_until = 0.0
        self.latest = None
        self.received = threading.Event()
        self.updates = queue.Queue(maxsize=100)

    def attach(self, conn):
        with self.lock:
            if self.controller is not None:
                return False
            self.controller = conn
            self.pending_until = 0
            self.latest = None
            return True

    def detach(self, conn):
        with self.lock:
            if self.controller is conn:
                self.controller = None
                self.pending_until = 0

    def receive(self, conn, packet):
        with self.lock:
            if self.controller is not conn:
                return
            self.latest = packet
            self.pending_until = 0
            try:
                self.updates.put_nowait(packet)
            except queue.Full:
                LOG.warning('HTTP queue full; sensor update dropped')
            self.received.set()
        LOG.info('Controller packet: %s', packet)

    def command(self, command):
        if command.startswith('SET_THRESH') or command in ('ENABLE_AUTO', 'DISABLE_AUTO'):
            return 'UNSUPPORTED: Command not implemented by current firmware'
        if command.encode('ascii', errors='ignore') not in COMMANDS:
            return 'UNKNOWN COMMAND'
        with self.lock:
            if self.controller is None:
                return 'FAIL: Controller not connected'
            if time.monotonic() < self.pending_until:
                return 'FAIL: Controller busy; wait for previous response'
            try:
                self.controller.sendall(command.encode('ascii'))
                self.pending_until = time.monotonic() + self.operation_timeout
            except OSError:
                self.controller = None
                self.pending_until = 0
                return 'FAIL: Controller connection lost'
        return 'SUCCESS'  # Forwarded only; subsequent binary packet carries device status.

    def publish_once(self, timeout=1):
        packet = self.updates.get(timeout=timeout)
        try:
            request = Request(self.web_api_url, data=json.dumps(packet.to_dict()).encode(),
                              headers={'Content-Type': 'application/json'}, method='POST')
            with urlopen(request, timeout=3) as response:
                LOG.info('Sensor update HTTP %s', response.status)
                return response.status
        finally:
            self.updates.task_done()

    def publish_loop(self):
        while True:
            try:
                self.publish_once()
            except queue.Empty:
                continue
            except Exception as exc:
                LOG.warning('Sensor update failed: %s', exc)

    def poll_loop(self, interval):
        while True:
            time.sleep(interval)
            self.command('FETCH')


class Handler(socketserver.BaseRequestHandler):
    def handle(self):
        conn = self.request
        gateway = self.server.gateway
        conn.settimeout(3)
        buf = bytearray()
        try:
            # TCP may split the handshake or combine it with the first binary packet.
            while len(buf) < 128:
                chunk = conn.recv(1024)
                if not chunk:
                    return
                buf.extend(chunk)
                if buf.startswith(HANDSHAKE):
                    if not gateway.attach(conn):
                        LOG.warning('Additional controller rejected')
                        return
                    self.controller_loop(gateway, buf[len(HANDSHAKE):])
                    return
                if HANDSHAKE.startswith(buf) or any(c.startswith(buf) and c != buf for c in COMMANDS):
                    continue
                command = bytes(buf).decode('ascii').strip()
                if command:
                    conn.sendall(gateway.command(command).encode('ascii'))
                return
        except (OSError, ValueError, UnicodeError) as exc:
            LOG.warning('TCP connection ended: %s', exc)
        finally:
            gateway.detach(conn)

    def controller_loop(self, gateway, remainder):
        buf = bytearray(remainder)
        # Timeout allows sendall to stay bounded. An idle device stays connected.
        while True:
            while len(buf) >= PACKET_SIZE:
                raw = bytes(buf[:PACKET_SIZE])
                del buf[:PACKET_SIZE]
                try:
                    gateway.receive(self.request, SensorData.from_binary(raw))
                except ValueError as exc:
                    LOG.warning('Invalid packet; reconnect controller: %s', exc)
                    return
            try:
                chunk = self.request.recv(4096)
            except socket.timeout:
                continue
            if not chunk:
                return
            buf.extend(chunk)


class FarmServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True

    def __init__(self, address, gateway):
        self.gateway = gateway
        super().__init__(address, Handler)


def main():
    logging.basicConfig(level=logging.INFO, format='%(asctime)s %(message)s')
    host = os.getenv('FARM_BIND_HOST', '127.0.0.1')
    port = int(os.getenv('FARM_SERVER_PORT', '8888'))
    api = os.getenv('WEB_API_URL', 'http://127.0.0.1:8000/api/update/sensors')
    gateway = Gateway(api)
    threading.Thread(target=gateway.publish_loop, daemon=True).start()
    threading.Thread(target=gateway.poll_loop, args=(5,), daemon=True).start()
    with FarmServer((host, port), gateway) as server:
        LOG.info('Listening on %s:%s (trusted LAN only)', host, port)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == '__main__':
    main()
