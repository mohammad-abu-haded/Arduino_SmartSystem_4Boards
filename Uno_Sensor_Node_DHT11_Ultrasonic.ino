#include <Wire.h>
#include "DHT.h"
#include <ArduinoJson.h>

#define MY_ADDR 0x08
#define DHTPIN 3
#define ultraPin 5
#define DHTTYPE DHT11
const uint8_t peers[] = { 0x01, 0x09 };

DHT dht(DHTPIN, DHTTYPE);

char currentCmd = '\0';
float lastTemp = 0;
float lastHumidity = 0;
float lastDist = 0;
char outBuffer[32];
char inBuffer[32];
unsigned long lastRead = 0;
volatile bool newDataReceived = false;

float readUltrasonic() {
  long duration;

  pinMode(ultraPin, OUTPUT);
  digitalWrite(ultraPin, LOW);
  delayMicroseconds(2);

  digitalWrite(ultraPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(ultraPin, LOW);

  pinMode(ultraPin, INPUT);
  duration = pulseIn(ultraPin, HIGH, 30000);

  if (duration == 0) return -1;

  return duration * 0.034 / 2;
}
void setup() {
  pinMode(ultraPin, OUTPUT);
  Wire.begin(MY_ADDR);
  Wire.onReceive(receiveEvent);

  dht.begin();
  Serial.begin(9600);
  lastTemp = dht.readTemperature();
  lastHumidity = dht.readHumidity();
  lastDist = readUltrasonic();
  lastRead = millis();
}

void loop() {
  if (millis() - lastRead > 500) {
    lastRead = millis();
    lastTemp = dht.readTemperature();
    lastHumidity = dht.readHumidity();
    lastDist = readUltrasonic();

    Serial.print(F("Temp = "));
    Serial.println(lastTemp);

    Serial.print(F("Hum = "));
    Serial.println(lastHumidity);

    Serial.print(F("Dist = "));
    Serial.println(lastDist);
  }

  if (newDataReceived) {
    newDataReceived = false;
    Serial.print(F("Received raw: "));
    Serial.println(inBuffer);
    StaticJsonDocument<64> doc;
    DeserializationError err = deserializeJson(doc, inBuffer);
    if (err) {
      Serial.print(F("Parse failed: "));
      Serial.println(err.c_str());
    } else {
      const char* p = doc["P"];
      currentCmd = p[0];
      if (currentCmd == 'T') {
        StaticJsonDocument<64> docOut;
        docOut["P"] = "T";
        docOut["T"] = lastTemp;
        docOut["H"] = lastHumidity;
        serializeJson(docOut, outBuffer);
        Serial.print(F("Sending: "));
        Serial.println(outBuffer);
        Wire.beginTransmission(peers[0]);
        Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
        Wire.endTransmission();
      } else if (currentCmd == 'U') {
        StaticJsonDocument<64> docOut;
        docOut["P"] = "U";
        docOut["U"] = lastDist;
        serializeJson(docOut, outBuffer);
        Serial.print(F("Sending: "));
        Serial.println(outBuffer);
        Wire.beginTransmission(peers[0]);
        Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
        Wire.endTransmission();
      }
    }
  }
}


void receiveEvent(int len) {
  int i = 0;

  while (Wire.available() && i < sizeof(inBuffer) - 1) {
    inBuffer[i++] = Wire.read();
  }
  inBuffer[i] = '\0';
  newDataReceived = true;
}