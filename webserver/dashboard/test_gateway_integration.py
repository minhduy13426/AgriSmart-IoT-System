"""Loopback integration tests, with a simulated STM32 controller (no hardware)."""
import socket
import sys
import threading
import time
from pathlib import Path
from unittest.mock import patch

from django.test import LiveServerTestCase
from .models import SensorData

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'farmserver'))
from farmserver import FarmServer, Gateway, PACKET


class GatewayIntegrationTests(LiveServerTestCase):
    def setUp(self):
        self.gateway = Gateway(self.live_server_url + '/api/update/sensors')
        self.server = FarmServer(('127.0.0.1', 0), self.gateway)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        connector = patch.multiple('dashboard.views', FARM_SERVER_IP='127.0.0.1',
                                   FARM_SERVER_PORT=self.server.server_address[1])
        connector.start()
        self.addCleanup(connector.stop)
        self.addCleanup(self.server.server_close)
        self.addCleanup(self.server.shutdown)

    def connect_controller(self):
        controller = socket.create_connection(self.server.server_address, timeout=2)
        self.addCleanup(controller.close)
        controller.sendall(b'FARM ')
        controller.sendall(b'CONNECT')
        deadline = time.monotonic() + 2
        while self.gateway.controller is None and time.monotonic() < deadline:
            time.sleep(.01)
        self.assertIsNotNone(self.gateway.controller)
        return controller

    def test_real_tcp_gateway_to_django(self):
        controller = self.connect_controller()
        response = self.client.get('/api/fetch')
        self.assertEqual(response.status_code, 200)
        self.assertEqual(controller.recv(1024), b'FETCH')
        packet = PACKET.pack(2, 27.5, 66.0, 44.0, 0)
        # Split and coalesce packets to exercise stream reassembly.
        controller.sendall(packet[:7])
        controller.sendall(packet[7:] + packet)
        self.assertEqual(self.gateway.publish_once(timeout=2), 200)
        self.assertEqual(self.gateway.publish_once(timeout=2), 200)
        self.assertEqual(SensorData.objects.count(), 2)
        self.assertEqual(self.client.get('/api/sensor/latest').json()['temperature'], 27.5)
        self.assertEqual(self.client.post('/api/pump/start').status_code, 200)
        self.assertEqual(controller.recv(1024), b'START PUMP')
        self.assertEqual(self.client.post('/api/pump/stop').status_code, 502)  # busy
        controller.sendall(PACKET.pack(2, 27.5, 66, 44, 1))
        self.assertEqual(self.gateway.publish_once(timeout=2), 200)
        self.assertEqual(self.client.post('/api/pump/stop').status_code, 200)
        self.assertEqual(controller.recv(1024), b'STOP PUMP')

    def test_disconnected_device(self):
        self.assertEqual(self.client.post('/api/pump/start').status_code, 502)
        self.assertEqual(SensorData.objects.count(), 0)
