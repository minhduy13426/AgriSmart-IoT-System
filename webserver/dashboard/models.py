from django.db import models

# Create your models here.

class SensorData(models.Model):
    temperature = models.FloatField()
    moisture = models.FloatField()
    humidity = models.FloatField()
    dateAdded = models.DateTimeField(auto_now_add=True)

    def __str__(self):
        return str(f'temperature: {self.temperature}, moisture: {self.moisture}, humidity: {self.humidity}, dateAdded: {self.dateAdded}')







