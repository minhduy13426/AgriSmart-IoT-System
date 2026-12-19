"""HTTP endpoints for the AgriSmart dashboard and farm TCP integration."""
import json
import math
import os
import socket

from django.http import HttpResponse, JsonResponse
from django.shortcuts import render
from django.views.decorators.csrf import csrf_exempt
from django.views.decorators.http import require_GET, require_POST

from dashboard.models import SensorData

FARM_SERVER_IP = os.environ.get("FARM_SERVER_IP", "localhost")
FARM_SERVER_PORT = int(os.environ.get("FARM_SERVER_PORT", "8888"))
FARM_SERVER_TIMEOUT = float(os.environ.get("FARM_SERVER_TIMEOUT", "3"))
BUFFER_SIZE = 1024


def _json_object(request):
    try:
        value = json.loads(request.body)
    except (ValueError, UnicodeError):
        raise ValueError("Invalid JSON") from None
    if not isinstance(value, dict):
        raise ValueError("Expected a JSON object")
    return value


def _number(value, field):
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{field} must be a number")
    try:
        number = float(value)
    except (OverflowError, ValueError):
        raise ValueError(f"{field} must be finite") from None
    if not math.isfinite(number):
        raise ValueError(f"{field} must be finite")
    return number


def _tcp_command(command, *, wait_for_reply=False):
    """Send the existing ASCII protocol command, with a bounded socket timeout."""
    with socket.create_connection(
        (FARM_SERVER_IP, FARM_SERVER_PORT), timeout=FARM_SERVER_TIMEOUT
    ) as conn:
        conn.settimeout(FARM_SERVER_TIMEOUT)
        conn.sendall(command.encode("ascii"))
        if wait_for_reply:
            reply = conn.recv(BUFFER_SIZE)
            if not reply:
                raise OSError("Gateway closed the connection without a reply")
            return reply.decode("ascii")
    return None


def _gateway_response(command, *, wait_for_reply=False):
    try:
        reply = _tcp_command(command, wait_for_reply=wait_for_reply)
    except TimeoutError:
        return JsonResponse({"error": "Farm gateway timed out"}, status=504)
    except (OSError, UnicodeError):
        return JsonResponse({"error": "Farm gateway unavailable or invalid response"}, status=502)
    if wait_for_reply:
        if reply.strip().upper().startswith(("FAIL", "UNKNOWN COMMAND", "UNSUPPORTED")):
            return JsonResponse({"op_status": reply}, status=502)
        return JsonResponse({"op_status": reply})
    # The original protocol does not wait for acknowledgement on these commands.
    return JsonResponse({"status": "sent", "confirmed": False})


@require_GET
def index(request):
    return render(request, "dashboard/index.html")


@csrf_exempt
@require_POST
def update_sensors_data(request):
    try:
        data = _json_object(request)
        values = {name: _number(data.get(name), name)
                  for name in ("temperature", "moisture", "humidity")}
    except ValueError as exc:
        return JsonResponse({"error": str(exc)}, status=400)
    SensorData.objects.create(**values)
    return HttpResponse("New sensor data saved successfully")


@csrf_exempt
@require_POST
def start_pump(request):
    return _gateway_response("START PUMP", wait_for_reply=True)


@csrf_exempt
@require_POST
def stop_pump(request):
    return _gateway_response("STOP PUMP", wait_for_reply=True)


@require_GET
def fetch(request):
    return _gateway_response("FETCH", wait_for_reply=True)


@require_GET
def sensor_latest(request):
    latest_data = SensorData.objects.last()
    if latest_data:
        return JsonResponse({
            "temperature": latest_data.temperature,
            "moisture": latest_data.moisture,
            "humidity": latest_data.humidity,
            "dateAdded": latest_data.dateAdded.isoformat(),
        })
    return JsonResponse({"error": "No sensor data available"})


@csrf_exempt
@require_POST
def set_threshold(request):
    try:
        data = _json_object(request)
        low, high = data.get("low"), data.get("high")
        if type(low) is not int or type(high) is not int or not 0 <= low < high <= 100:
            raise ValueError("Thresholds must be integers: 0 <= low < high <= 100")
    except ValueError as exc:
        return JsonResponse({"error": str(exc)}, status=400)
    return JsonResponse({"error": "Threshold control is not implemented in the current firmware", "confirmed": False}, status=501)


@csrf_exempt
@require_POST
def auto_mode(request):
    try:
        data = _json_object(request)
        if type(data.get("auto_mode")) is not bool:
            raise ValueError("auto_mode must be a boolean")
    except ValueError as exc:
        return JsonResponse({"error": str(exc)}, status=400)
    return JsonResponse({"error": "Automatic mode is not implemented in the current firmware", "confirmed": False}, status=501)
