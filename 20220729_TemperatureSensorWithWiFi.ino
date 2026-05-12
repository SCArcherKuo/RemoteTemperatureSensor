/*
  WriteMultipleFields
  
  Description: Writes values to fields 1,2,3,4 and status in a single ThingSpeak update every 20 seconds.
  
  Hardware: ESP8266 based boards
  
  !!! IMPORTANT - Modify the secrets.h file for this project with your network connection and ThingSpeak channel details. !!!
  
  Note:
  - Requires ESP8266WiFi library and ESP8622 board add-on. See https://github.com/esp8266/Arduino for details.
  - Select the target hardware from the Tools->Board menu
  - This example is written for a network using WPA encryption. For WEP or WPA, change the WiFi.begin() call accordingly.
  
  ThingSpeak ( https://www.thingspeak.com ) is an analytic IoT platform service that allows you to aggregate, visualize, and 
  analyze live data streams in the cloud. Visit https://www.thingspeak.com to sign up for a free account and create a channel.  
  
  Documentation for the ThingSpeak Communication Library for Arduino is in the README.md folder where the library was installed.
  See https://www.mathworks.com/help/thingspeak/index.html for the full ThingSpeak documentation.
  
  For licensing information, see the accompanying license file.
  
  Copyright 2020, The MathWorks, Inc.
*/

#define TS_ENABLE_SSL // For HTTPS SSL connection

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include "SecretsWiFi.h"
#include "TemperatureDS18B20.h"
#include "DisplayLCD1602.h"
#include "TimeDS3231.h"
#include "ThingSpeak.h" // always include thingspeak header file after other header files and custom macros

// Set up for WiFi
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
int keyIndex = 0;  // your network key Index number (needed only for WEP)
WiFiClientSecure  client;

// Fingerprint check, make sure that the certificate has not expired.
const char * fingerprint = NULL; // use SECRET_SHA1_FINGERPRINT for fingerprint check

// Set up for ThingSpeak
unsigned long myChannelNumber = SECRET_CH_ID;
const char * myWriteAPIKey = SECRET_WRITE_APIKEY;
int recordingIntervalSec = 60; // Update the channel every 60 seconds
int countingSec = 0;

// Variables to store temperature value and status
float sensorTemp;
float roomTemp;
String myStatus;

// Set up for IR sensor
int IRsensor = 2;
int humanMoving = 1;
int lightOnSec = 10;
int lightOnResetSec = 180; // Light off after 180 seconds

void setup () 
{
  Serial.begin(9600); // Set serial port speed
  Serial.println("");
  
  pinMode(IRsensor, INPUT);

  WiFi.mode(WIFI_STA);

  if(fingerprint!=NULL){
    client.setFingerprint(fingerprint);
  }
  else{
    client.setInsecure(); // To perform a simple SSL Encryption
  }
  
  ThingSpeak.begin(client);  // Initialize ThingSpeak

  tempSensors.begin();  // Start up the DS18B20 library
  tempSensors.setResolution(12);

  // for i2c variants, this must be called first.
  Wire.begin();

  // set up the LCD's number of columns and rows, must be called.
  LCD.begin(16, 2);

//  // most backpacks have the backlight on pin 3.
  LCD.configureBacklightPin(3);
  LCD.backlight();

  Serial.print('Time and date set');
  if (! RTC.begin()) {
    Serial.println("Couldn't find RTC");
    Serial.flush();
    while (1) delay(10);
  }

  if (RTC.lostPower()) {
    Serial.println("RTC lost power, let's set the time!");
    // When time needs to be set on a new device, or after a power loss, the
    // following line sets the RTC to the date & time this sketch was compiled
    RTC.adjust(DateTime(F(__DATE__), F(__TIME__)));
    // This line sets the RTC with an explicit date & time, for example to set
    // January 21, 2014 at 3am you would call:
    // RTC.adjust(DateTime(2014, 1, 21, 3, 0, 0));
  }

  // When time needs to be re-set on a previously configured device, the
  // following line sets the RTC to the date & time this sketch was compiled
  // RTC.adjust(DateTime(F(__DATE__), F(__TIME__)));
  // This line sets the RTC with an explicit date & time, for example to set
  // January 21, 2014 at 3am you would call:
  // RTC.adjust(DateTime(2014, 1, 21, 3, 0, 0));

  LCD.setCursor(0, 0);
  LCD.print("Save temperature");
  LCD.setCursor(0, 1);
  LCD.print("on the cloud.");
  delay(3000);
  LCD.clear();
}
 
void loop () {

  // Connect or reconnect to WiFi
  while(WiFi.status() != WL_CONNECTED){
    LCD.setCursor(0, 0);
    LCD.print("Connecting Y5___");
    WiFi.begin(ssid, pass);  // Connect to WPA/WPA2 network. Change this line if using open or WEP network
    LCD.setCursor(0, 1);
    while (WiFi.status() != WL_CONNECTED) {
      delay(1000);
      LCD.print(".");
    }
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("Connected!");
    delay(3000);
    LCD.clear();
  }
  
  DateTime now = RTC.now();
  unixtimeSec = now.unixtime(); //seconds since midnight 1/1/1970
  roomTemp = RTC.getTemperature();
  sensorTemp = readDSTemperatureC();
  humanMoving = digitalRead(IRsensor);
  if (humanMoving == 1) {
    lightOnSec = lightOnResetSec;
  }
  Serial.print(humanMoving);
  Serial.print(':');
  Serial.println(lightOnSec);

  if (lightOnSec > 0) {
    LCD.backlight();

    char buf[50];
    sprintf(
      buf, "%4d%02d%02d %02d%02d%02d",
      now.year(), now.month(), now.day(),
      now.hour(), now.minute(), now.second()
    );
    LCD.setCursor(0, 0);
    LCD.print(buf);

    LCD.setCursor(0, 1);
    LCD.print("RT/F:");
    LCD.print(roomTemp);
    LCD.print("/");
    LCD.setCursor(11, 1);
    LCD.print(sensorTemp);

    lightOnSec--;
  } else {
    LCD.clear();
    LCD.noBacklight();  
  }

  if (countingSec == recordingIntervalSec) {
    countingSec = 0;
  
    // set the fields with the values
    ThingSpeak.setField(1, sensorTemp);
    ThingSpeak.setField(2, roomTemp);
    ThingSpeak.setField(3, unixtimeSec);
    
    // set the status
    myStatus = String(unixtimeSec);
    ThingSpeak.setStatus(myStatus);
    
    // write to the ThingSpeak channel
    int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    if (lightOnSec > 0) {
      if(x == 200){
        LCD.clear();
        LCD.setCursor(0, 0);
        LCD.print("Channel update");
        LCD.setCursor(0, 1);
        LCD.print("successful.");
        delay(2000);
        countingSec+=2;
        LCD.clear();
      }
      else{
        LCD.clear();
        LCD.setCursor(0, 0);
        LCD.print("Failed to update");
        LCD.setCursor(0, 1);
        LCD.print("channel.");
        delay(2000);
        countingSec+=2;
        LCD.clear();
        LCD.setCursor(0, 0);
        LCD.print("HTTP error code:");
        LCD.setCursor(0, 1);
        LCD.print(String(x));
        delay(5000);
        countingSec+=5;
        LCD.clear();
      }
    }
  }
  
  delay(1000);
  countingSec++;
}
