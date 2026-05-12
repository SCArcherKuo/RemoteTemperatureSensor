#include <OneWire.h>
#include <DallasTemperature.h>


// Set up for temperature moniter DS18B20
#define ONE_WIRE_BUS 0  // Data wire is connected to GPIO 0
OneWire oneWire(ONE_WIRE_BUS);  // Setup a oneWire instance to communicate with any OneWire devices
DallasTemperature tempSensors(&oneWire);  // Pass our oneWire reference to Dallas Temperature sensor 

float readDSTemperatureC() {
  // Call sensors.requestTemperatures() to issue a global temperature and Requests to all devices on the bus
  tempSensors.requestTemperatures(); 
  float tempC = tempSensors.getTempCByIndex(0);

  if(tempC == -127.00) {
    Serial.println("Failed to read from DS18B20 sensor");
    return 888;
  } else {
    Serial.print("Temperature Celsius: ");
    Serial.println(tempC); 
  }
  return tempC;
}

float readDSTemperatureF() {
  // Call tempSensors.requestTemperatures() to issue a global temperature and Requests to all devices on the bus
  tempSensors.requestTemperatures(); 
  float tempF = tempSensors.getTempFByIndex(0);

  if(int(tempF) == -196){
    Serial.println("Failed to read from DS18B20 sensor");
    return 888;
  } else {
    Serial.print("Temperature Fahrenheit: ");
    Serial.println(tempF);
  }
  return tempF;
}
