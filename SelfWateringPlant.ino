/* ----------------------------------------------------------------------------------
This baseline program serves as a starting point for your ENGR111 final project. 
Please customize it by adding or modifying any necessary variables, variable values, 
functions, and commands to operate the Analog/Digital Sensors and Minipump, 
ensuring your system meets the performance requirements. 
Be sure to review the comments carefully, as they contain helpful hints and guidance.

Stevens Institute of Technology - IDEaS Program 2025/ENGR111 
-----------------------------------------------------------------------------------*/

#include <DHT.h>
//#include <DHT_U.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include "SystemLogic.h"     //This header contains certificate info for MQTT connection
#include <Adafruit_Sensor.h>

#define DHTTYPE DHT11
float photocellreading;
#define minipump_pin2

// Global variable declarations or pin number settings can be done before the setup() function.
// Pin definitions
// Note! Pin number should match the actual PIN# used in your circuit
const int DHT_PIN = 17;      
const int PHOTOCELL_PIN = 35;
const int SOIL_PIN = 39;
const int PUMP_PIN = 2;

// WiFi credentials
const char* WIFI_NAME = "Stevens-IoT";
const char* WIFI_PASS = "nMN882cmg7";

// MQTT configuration
const char* MQTT_SERVER = "98db5050a791439c98eac188febfecbe.s2.eu.hivemq.cloud";
const char* MQTT_USER = "stevens";
const char* MQTT_PASS = "Stevens@1870";
const int MQTT_PORT = 8883;

// Team information 
// You must follow the Topic naming protocol!
const String YEAR = "2025";
const String CLASS = "ENGR111";
const String SECTION = "N";                // Use your section name
const String GROUP_NUMBER = "10";          // Use your group number

// Sensor configuration
// Important! The values of below two variables should be updated with the values
//            ​​measured by testing your Capacitive Soil Moisture sensor.
const int SOIL_MAXWET = 1600; // went up to be higher
const int SOIL_MAXDRY = 3100; //around 2000

// VariableS for setting the operating range of the pump
const int PUMP_ON_ANGLE = 180;
const int PUMP_OFF_ANGLE= 90;

const int publishInterval = 5000;    // test sampling time change to 600000n(10 minutes) for operation
unsigned long day_time = 60000*60*24; // 1 day
unsigned long previous_time = 0; 

void setup() 
{
  delay(random(1000,8000));
  wifi_start();
  mqtt_start();
  enable_sensors();
  pinMode(17, INPUT);
  dht.begin();
  Serial.begin(115200);
  previous_time = 0;
  // You may need additional functions in here
}
void loop() 
{
  mqtt_loop();
  
  int soilhumidity = analogRead(SOIL_PIN);
  // Below commands convert(map) measured values ​​to values ​​between 0 and 100%
  int soilPercent = map(soilhumidity, SOIL_MAXWET, SOIL_MAXDRY, 100, 0);
  Serial.print("Soil Humidity Reading: ");
  Serial.print(soilPercent);
  Serial.println(" %");

  int Temperature = dht.readTemperature();
  // Read humidity as %
  int Humidity = dht.readHumidity();
  Serial.print("Temp:");
  Serial.println(Temperature);
  Serial.print("Hum:");
  Serial.println(Humidity);
  
  //float photocellreading = analogRead(PHOTOCELL_PIN);
  Serial.print("Analog reading (Lux value): "); 
  //float Vo = (3.3/4095 * photocellreading;
  float Vo = (3.3/4095) * analogRead(35);
  float Rp = 3.3 * 10000/Vo - 10000;
  float LuxValue = 0.0002 * (Rp*Rp) - (1.9043 * Rp) + 6028.9;
  Serial.println(LuxValue);
  
  
  char pubString_soil_hum[8];     // Character array variable
  // Below command Determines the format of the output data (the number of significant digits)
  dtostrf(soilPercent, 1, 2, pubString_soil_hum);  //dtostrf(float_value, min_width, num_digits_after_decimal, where_to_store_string)
  String soilTopic = YEAR + "/" + CLASS + "/" + SECTION + "/" + GROUP_NUMBER + "/" + "Soil_hum";

   char pubString_temp[8];     // Character array variable
  // Below command Determines the format of the output data (the number of significant digits)
  dtostrf(Temperature, 1, 2, pubString_temp);  //dtostrf(float_value, min_width, num_digits_after_decimal, where_to_store_string)
  String tempTopic = YEAR + "/" + CLASS + "/" + SECTION + "/" + GROUP_NUMBER + "/" + "Temp";

   char pubString_lux[8];     // Character array variable
  // Below command Determines the format of the output data (the number of significant digits)
  dtostrf(LuxValue, 1, 2, pubString_lux);  //dtostrf(float_value, min_width, num_digits_after_decimal, where_to_store_string)
  String luxTopic = YEAR + "/" + CLASS + "/" + SECTION + "/" + GROUP_NUMBER + "/" + "Lux";

   char pubString_hum[8];     // Character array variable
  // Below command Determines the format of the output data (the number of significant digits)
  dtostrf(Humidity, 1, 2, pubString_hum);  //dtostrf(float_value, min_width, num_digits_after_decimal, where_to_store_string)
  String humTopic = YEAR + "/" + CLASS + "/" + SECTION + "/" + GROUP_NUMBER + "/" + "Hum";
  
  
  //Non-blocking MQTT publish & delay
  client.publish(soilTopic.c_str(), pubString_soil_hum); 
  client.publish(tempTopic.c_str(), pubString_temp); 
  client.publish(luxTopic.c_str(), pubString_lux); 
  client.publish(humTopic.c_str(), pubString_hum); // publish
  delay(20000);

  if(soilPercent > 80)
  {
    Serial.println("soil is too wet");
  }
  else if (soilPercent <= 80 && soilPercent >= 30)
  {
    Serial.println("soil is good (:");
  }
  else
  {
    Serial.println("soil is to dry add water");
  }
  //plant watering logic if 24 hours past since last watering 
  unsigned long elapsed_time; 
  elapsed_time = millis();

  if((elapsed_time - previous_time) > day_time || soilPercent <= 30) 
  {
    previous_time = elapsed_time;
    Serial.print("water at time =");
    Serial.println(elapsed_time);
    //start pump for 10 seconds = 10ML
    mypump.attach(PUMP_PIN, 1000, 2000);
    mypump.write(PUMP_ON_ANGLE);
    delay(10000); //contributes to open time
    mypump.write(PUMP_OFF_ANGLE);
    delay(500); //contributes to close time
    mypump.detach(); 
  }
}
