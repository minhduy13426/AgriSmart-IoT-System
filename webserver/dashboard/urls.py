from django.urls import path

from . import views

app_name = "dashboard"
urlpatterns = [
    path("", views.index, name="index"),
    path('api/update/sensors', views.update_sensors_data, name='update_sensors_data'),
    path('api/pump/start', views.start_pump, name='pump_start'),
    path('api/pump/stop', views.stop_pump, name='pump_stop'),
    path('api/fetch', views.fetch, name='fetch'),
    path('api/sensor/latest', views.sensor_latest, name='fetch_data'),
    path('api/threshold', views.set_threshold, name='set_threshold'),
    path('api/auto-mode', views.auto_mode, name='auto_mode'),
]