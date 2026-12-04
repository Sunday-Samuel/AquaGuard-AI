#include <LiquidCrystal.h>
#include <OneWire.h>
#include <DallasTemperature.h>

//==================================================
// LCD Pins
//==================================================
const int rs = 12;
const int en = 11;
const int d4 = 10;
const int d5 = 9;
const int d6 = 8;
const int d7 = 7;

LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

//==================================================
// Ultrasonic Sensor
//==================================================
const int trigPin = 6;
const int echoPin = 5; 

//==================================================
// Alarm Devices
//==================================================
const int redPin = 4;
const int buzzer = 2;
const int relayPin = 13;

//==================================================
// DS18B20
//==================================================
const int ONE_WIRE_BUS = 3;

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

//==================================================
// Tank Parameters
//==================================================
const float tankHeight = 100.0;      // Tank height in cm (1 metre)
const float threshold = 92.0;        // Alarm when tank is below 92 percent
const float tempLimit = 31.0;        // Alarm when temperature is above 31 C

//==================================================
// Variables
//==================================================


long duration;
float distance;
float waterLevel;
float waterPercentage;
float DOsat;
float tempC;

bool pumpRunning = false;

//==================================================
// Setup
//==================================================
void setup()
{
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
 
  pinMode(redPin, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);   // Pump OFF at startup

  sensors.begin();

  lcd.begin(16, 2);

  lcd.print(" AquaGuard");
  lcd.setCursor(0,1);
  lcd.print("Initializing");
  delay(1000);

  lcd.clear();
}

//==================================================
// Loop
//==================================================
void loop()
{

    
  //------------------------------------------
  // Read Temperature
  //------------------------------------------
  sensors.requestTemperatures();
  tempC = sensors.getTempCByIndex(0);

  //------------------------------------------
  // Read Distance
  //------------------------------------------
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);

  distance = duration * 0.0343 / 2.0;

  //------------------------------------------
  // Calculate Water Level
  //------------------------------------------
  waterLevel = tankHeight - distance;

  if (waterLevel < 0)
    waterLevel = 0;

  if (waterLevel > tankHeight)
    waterLevel = tankHeight;

  //------------------------------------------
  // Percentage
  //------------------------------------------
  waterPercentage = (waterLevel / tankHeight) * 100.0;

//------------------------------------------
// Pump Control
//------------------------------------------
if (waterPercentage < 92.0)
{
    digitalWrite(relayPin, HIGH);   // Pump ON
    pumpRunning = true;
}
else
{
    digitalWrite(relayPin, LOW);    // Pump OFF
    pumpRunning = false;
}

  //------------------------------------------
  // Estimated DO Saturation
  //------------------------------------------
  if (tempC != DEVICE_DISCONNECTED_C)
  {
    DOsat =
      14.652
      - (0.41022 * tempC)
      + (0.007991 * tempC * tempC)
      - (0.000077774 * tempC * tempC * tempC);
  }

//------------------------------------------
// Serial Monitor
//------------------------------------------

Serial.println();
Serial.println("======================================");
Serial.println("      AquaGuard Monitoring System");
Serial.println("======================================");

if (tempC == DEVICE_DISCONNECTED_C)
{
    Serial.println("Temperature  : ERROR");
}
else
{
    Serial.print("Temperature  : ");
    Serial.print(tempC, 1);
    Serial.println(" C");

    Serial.print("Estimated DO : ");
    Serial.print(DOsat, 2);
    Serial.println(" mg/L");
}

Serial.print("Distance     : ");
Serial.print(distance, 1);
Serial.println(" cm");

Serial.print("Water Level  : ");
Serial.print(waterLevel, 1);
Serial.println(" cm");

Serial.print("Tank Filled  : ");
Serial.print(waterPercentage, 1);
Serial.println("%");

Serial.print("Pump Status  : ");
Serial.println(pumpRunning ? "RUNNING" : "OFF");

Serial.print("Alarm Status : ");
Serial.println((waterPercentage < threshold || (tempC != DEVICE_DISCONNECTED_C && tempC > tempLimit)) ? "CAUTION" : "NORMAL");
Serial.println();

Serial.println("JSON_START");

Serial.print("{");
Serial.print("\"device\":\"AquaGuard\",");
Serial.print("\"timestamp_ms\":");
Serial.print(millis());

Serial.print(",\"temperature_c\":");
if (tempC == DEVICE_DISCONNECTED_C)
    Serial.print("null");
else
    Serial.print(tempC, 1);

Serial.print(",\"estimated_do\":");
if (tempC == DEVICE_DISCONNECTED_C)
    Serial.print("null");
else
    Serial.print(DOsat, 2);

Serial.print(",\"distance_cm\":");
Serial.print(distance, 1);

Serial.print(",\"water_level_cm\":");
Serial.print(waterLevel, 1);

Serial.print(",\"tank_percentage\":");
Serial.print(waterPercentage, 1);

Serial.print(",\"pump_running\":");
Serial.print(pumpRunning ? "true" : "false");

Serial.print(",\"alarm\":\"");
Serial.print((waterPercentage < threshold || (tempC != DEVICE_DISCONNECTED_C && tempC > tempLimit)) ? "CAUTION" : "NORMAL");
Serial.println("\"}");

Serial.println("JSON_END");


  //------------------------------------------
  // Alarm
  //------------------------------------------
  if (waterPercentage < threshold || (tempC != DEVICE_DISCONNECTED_C && tempC > tempLimit))
  {
    digitalWrite(redPin,HIGH);
    tone(buzzer,4500);
  }
  else
  {
    digitalWrite(redPin,LOW);
    noTone(buzzer);
  }

  //------------------------------------------
  // LCD SCREEN 1
  //------------------------------------------
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("Temp:");
  
  if (tempC == DEVICE_DISCONNECTED_C)
  {
      lcd.print("ERROR");
  }
  else
  {
      lcd.print(tempC,1);
      lcd.print((char)223);
      lcd.print("C");
  }


  
  lcd.setCursor(0,1);
  lcd.print("Level:");
  lcd.print(waterLevel,1);
  lcd.print("cm");

  delay(1000);

  //------------------------------------------
  // LCD SCREEN 2
  //------------------------------------------
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("Tank Filled");

  lcd.setCursor(0,1);
  lcd.print(waterPercentage,1);
  lcd.print("%");

  delay(1000);

  //------------------------------------------
  // LCD SCREEN 3
  //------------------------------------------
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("Est. DO");

  lcd.setCursor(0,1);
  lcd.print(DOsat,2);
  lcd.print(" mg/L");

  delay(1000);


//------------------------------------------
// LCD SCREEN 4 (Only when Pump is Running)
//------------------------------------------
if (pumpRunning)
{
    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("Pump Status");

    lcd.setCursor(0,1);
    lcd.print("PUMPING...");

    delay(1000);
}

  
}