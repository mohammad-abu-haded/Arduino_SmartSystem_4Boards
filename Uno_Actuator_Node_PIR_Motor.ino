#include <Wire.h>
#include <ArduinoJson.h>

#define MY_ADDR 0x09
#define DC_Motor 5
int pirPin = 2;
int ledPin = 3;
int speaker = 11;
const uint8_t peers[] = { 0x01, 0x08 };
char currentCmd = '\0';
char outBuffer[64];
char inBuffer[128];
int speed = 0;
volatile char modeSelected = '\0';
volatile bool newDataReceived = false;

void setup() {
  pinMode(pirPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(speaker, OUTPUT);
  pinMode(DC_Motor, OUTPUT);  //DC Motor
  Wire.begin(MY_ADDR);
  Wire.onReceive(receiveEvent);
  Serial.begin(9600);
}

void loop() {
  analogWrite(DC_Motor, speed);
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
      const char* m = doc["M"];
      modeSelected = m[0];
      if (modeSelected != '2') {
        digitalWrite(ledPin, LOW);
        digitalWrite(speaker, LOW);
      }
      switch (currentCmd) {
        case 'M':
          speed = doc["S"];
          Serial.print(F("Speed: "));
          Serial.println(speed);
          break;

        case 'D':
          int motion = digitalRead(pirPin);
          StaticJsonDocument<32> doc;

          if (motion == HIGH) {
            Serial.println("Motion Detected!");
            digitalWrite(ledPin, HIGH);
            digitalWrite(speaker, HIGH);
            doc["P"] = "D";
            doc["D"] = 1;
          } else {
            Serial.println("No Motion");
            digitalWrite(ledPin, LOW);
            digitalWrite(speaker, LOW);
            doc["P"] = "D";
            doc["D"] = 0;
          }
          serializeJson(doc, outBuffer);
          Serial.print(F("Sending: "));
          Serial.println(outBuffer);
          Wire.beginTransmission(peers[0]);
          Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
          Wire.endTransmission();
          break;
        default:
          break;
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