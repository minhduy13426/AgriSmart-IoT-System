"""API contract tests; the farm gateway is mocked, never a physical pump."""
from unittest.mock import patch

from django.test import TestCase
from django.urls import reverse

from .models import SensorData


class SensorApiTests(TestCase):
    def test_dashboard(self):
        self.assertEqual(self.client.get("/").status_code, 200)

    def test_empty_database(self):
        self.assertIn("error", self.client.get("/api/sensor/latest").json())

    def test_save_and_read(self):
        response = self.client.post("/api/update/sensors", {
            "temperature": 27.2, "moisture": 45, "humidity": 65,
        }, content_type="application/json")
        self.assertEqual(response.status_code, 200)
        self.assertEqual(SensorData.objects.count(), 1)
        self.assertEqual(self.client.get("/api/sensor/latest").json()["temperature"], 27.2)

    def test_invalid_sensor_data(self):
        for payload in ('{', '[]', '{"temperature": 1}', '{"temperature":true,"moisture":1,"humidity":1}', '{"temperature":NaN,"moisture":1,"humidity":1}'):
            with self.subTest(payload=payload):
                self.assertEqual(self.client.post("/api/update/sensors", payload, content_type="application/json").status_code, 400)
        self.assertEqual(SensorData.objects.count(), 0)

    def test_wrong_method(self):
        self.assertEqual(self.client.get("/api/update/sensors").status_code, 405)


class CommandApiTests(TestCase):
    @patch("dashboard.views._tcp_command", return_value="SUCCESS")
    def test_pump_commands(self, send):
        for path, command in (("start", "START PUMP"), ("stop", "STOP PUMP")):
            response = self.client.post(f"/api/pump/{path}")
            self.assertEqual(response.json(), {"op_status": "SUCCESS"})
            send.assert_called_with(command, wait_for_reply=True)

    @patch("dashboard.views._tcp_command", return_value="FAIL: Controller not connected")
    def test_gateway_failure(self, send):
        self.assertEqual(self.client.post("/api/pump/start").status_code, 502)

    @patch("dashboard.views._tcp_command", side_effect=TimeoutError)
    def test_gateway_timeout(self, send):
        self.assertEqual(self.client.get("/api/fetch").status_code, 504)

    @patch("dashboard.views._tcp_command", side_effect=ConnectionRefusedError)
    def test_gateway_unavailable(self, send):
        self.assertEqual(self.client.post("/api/pump/stop").status_code, 502)

    @patch("dashboard.views._tcp_command", return_value=None)
    def test_threshold(self, send):
        response = self.client.post("/api/threshold", {"low": 20, "high": 60}, content_type="application/json")
        self.assertEqual(response.status_code, 501)
        self.assertFalse(response.json()["confirmed"])
        for values in ({"low": 60, "high": 20}, {"low": -1, "high": 30}, {"low": 20, "high": 101}, {"low": "20", "high": 60}):
            self.assertEqual(self.client.post("/api/threshold", values, content_type="application/json").status_code, 400)
        send.assert_not_called()

    @patch("dashboard.views._tcp_command", return_value=None)
    def test_auto_mode(self, send):
        for value, command in ((True, "ENABLE_AUTO"), (False, "DISABLE_AUTO")):
            response = self.client.post("/api/auto-mode", {"auto_mode": value}, content_type="application/json")
            self.assertEqual(response.status_code, 501)
            self.assertFalse(response.json()["confirmed"])
            send.assert_not_called()
        self.assertEqual(self.client.post("/api/auto-mode", {"auto_mode": "false"}, content_type="application/json").status_code, 400)

    def test_reverse_urls(self):
        self.assertEqual(reverse("dashboard:pump_stop"), "/api/pump/stop")
        self.assertEqual(reverse("dashboard:fetch"), "/api/fetch")

    @patch("dashboard.views.socket.create_connection")
    def test_tcp_send(self, connect):
        from .views import _tcp_command, FARM_SERVER_TIMEOUT
        conn = connect.return_value.__enter__.return_value
        conn.recv.return_value = b"SUCCESS"
        self.assertEqual(_tcp_command("FETCH", wait_for_reply=True), "SUCCESS")
        conn.settimeout.assert_called_once_with(FARM_SERVER_TIMEOUT)
        conn.sendall.assert_called_once_with(b"FETCH")
