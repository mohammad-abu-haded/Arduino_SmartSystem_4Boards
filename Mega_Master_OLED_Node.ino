#include <Wire.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_RESET 4
#define MY_ADDR 0x01

Adafruit_SSD1306 display(OLED_RESET);
const uint8_t peers[] = { 0x08, 0x09 };
char outBuffer[64];
char outBuffer2[64];
char outBuffer3[64];
char inBuffer[64];
char currentCmd = '\0';
unsigned long lastTempRequest = 0;
unsigned long lastMotionRequest = 0;
unsigned long lastUltrasonicRequest = 0;
unsigned long lastUltrasonicTime = 0;
volatile bool newDataReceived = false;
volatile char modeSelected = '\0';
volatile char prevModeSelected = '\0';
bool lastMotion = false;
float lastUltrasonic = 0;
bool hasUltrasonic = false;
bool waitingResponse = false;
char pendingRequest = '\0';
unsigned long requestTime = 0;
#define ledPin 6
void setup() {
  pinMode(2, INPUT);
  pinMode(3, INPUT);
  pinMode(18, INPUT);
  pinMode(ledPin, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(2), ISR1, RISING);
  attachInterrupt(digitalPinToInterrupt(3), ISR2, RISING);
  attachInterrupt(digitalPinToInterrupt(18), ISR3, RISING);
  Wire.begin(MY_ADDR);
  Wire.setWireTimeout(10000, true);
  Wire.onReceive(receiveEvent);

  Serial.begin(9600);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.display();
}

void loop() {
  unsigned long now = millis();

  switch (modeSelected) {
    case '1':
      if (prevModeSelected == '2') {
        int speed = 0;
        StaticJsonDocument<64> docOut;
        docOut["P"] = "M";
        docOut["S"] = speed;
        docOut["M"] = "1";
        serializeJson(docOut, outBuffer);
        Serial.print(F("Sending M: "));
        Serial.println(outBuffer);
        Wire.beginTransmission(peers[1]);
        Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
        Wire.endTransmission();
      }
      if (!waitingResponse) {
        if (now - lastTempRequest >= 500) {
          lastTempRequest = now;

          StaticJsonDocument<32> doc1;
          doc1["P"] = "T";
          serializeJson(doc1, outBuffer);

          Serial.print(F("Sending T: "));
          Serial.println(outBuffer);

          Wire.beginTransmission(peers[0]);
          Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
          Wire.endTransmission();

          waitingResponse = true;
          pendingRequest = 'T';
          requestTime = now;
        }
      }

      if (waitingResponse && now - requestTime > 300) {
        Serial.println(F("Response timeout"));
        waitingResponse = false;
        pendingRequest = '\0';
      }
      break;
    case '2':
      if (!waitingResponse) {
        if (now - lastTempRequest >= 500) {
          lastTempRequest = now;

          StaticJsonDocument<32> doc1;
          doc1["P"] = "T";
          serializeJson(doc1, outBuffer);

          Serial.print(F("Sending T: "));
          Serial.println(outBuffer);

          Wire.beginTransmission(peers[0]);
          Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
          Wire.endTransmission();

          waitingResponse = true;
          pendingRequest = 'T';
          requestTime = now;
        } else if (now - lastMotionRequest >= 500) {
          lastMotionRequest = now;

          StaticJsonDocument<32> doc2;
          doc2["P"] = "D";
          serializeJson(doc2, outBuffer2);

          Serial.print(F("Sending D: "));
          Serial.println(outBuffer2);

          Wire.beginTransmission(peers[1]);
          Wire.write((uint8_t*)outBuffer2, strlen(outBuffer2));
          Wire.endTransmission();

          waitingResponse = true;
          pendingRequest = 'D';
          requestTime = now;
        } else if (lastMotion == true && now - lastUltrasonicRequest >= 500) {
          lastUltrasonicRequest = now;
          StaticJsonDocument<32> doc3;
          doc3["P"] = "U";
          serializeJson(doc3, outBuffer3);

          Serial.print(F("Sending U: "));
          Serial.println(outBuffer3);
          Wire.beginTransmission(peers[0]);
          Wire.write((uint8_t*)outBuffer3, strlen(outBuffer3));
          Wire.endTransmission();
          waitingResponse = true;
          pendingRequest = 'U';
        }
      }

      if (waitingResponse && now - requestTime > 300) {
        Serial.println(F("Response timeout"));
        if (pendingRequest == 'U') {
          hasUltrasonic = false;
        }
        waitingResponse = false;
        pendingRequest = '\0';
      }
      break;

    case '3':
      if (prevModeSelected == '2') {
        int speed = 0;
        StaticJsonDocument<64> docOut;
        docOut["P"] = "M";
        docOut["S"] = speed;
        docOut["M"] = "3";
        serializeJson(docOut, outBuffer);
        Serial.print(F("Sending M: "));
        Serial.println(outBuffer);
        Wire.beginTransmission(peers[1]);
        Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
        Wire.endTransmission();
      }
      break;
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
      if (p && p[0] != '\0') {
        currentCmd = p[0];
      } else {
        currentCmd = '\0';
      }

      waitingResponse = false;
      pendingRequest = '\0';

      switch (currentCmd) {
        case 'T':
          {
            Serial.println("T response received");

            float t = doc["T"].as<float>();
            float h = doc["H"].as<float>();

            Serial.print(F("T -> "));
            Serial.println(t);
            Serial.print(F("H -> "));
            Serial.println(h);

            display.clearDisplay();
            display.setTextSize(1);
            display.setTextColor(WHITE);

            display.setCursor(0, 0);
            display.print(F("Temp: "));
            display.print(t);
            display.print(F(" C"));

            display.setCursor(0, 8);
            display.print(F("Hum : "));
            display.print(h);
            display.print(F(" %"));
            display.setCursor(0, 16);
            if (modeSelected == '2') {
              display.print(F("Motion: "));
              if (lastMotion) {
                display.print(F("YES"));
                if (hasUltrasonic && now - lastUltrasonicTime <= 1000) {
                  display.setCursor(0, 24);
                  display.print(F("Dist: "));
                  display.print(lastUltrasonic);
                  display.print(F(" cm"));
                }
              }
              else {
                display.print(F("NO"));
              }
            }

            display.display();
            if (modeSelected == '2') {

              int speedTemp = map(t, 25, 40, 0, 255);
              int speedHum = map(h, 50, 80, 0, 255);
              speedTemp = constrain(speedTemp, 0, 255);
              speedHum = constrain(speedHum, 0, 255);
              int speed = max(speedTemp, speedHum);
              speed = constrain(speed, 0, 255);

              StaticJsonDocument<64> docOut;
              docOut["P"] = "M";
              docOut["S"] = speed;
              docOut["M"] = "2";
              serializeJson(docOut, outBuffer);

              Serial.print(F("Sending M: "));
              Serial.println(outBuffer);

              Wire.beginTransmission(peers[1]);
              Wire.write((uint8_t*)outBuffer, strlen(outBuffer));
              Wire.endTransmission();
            }
            break;
          }

        case 'D':
          {
            Serial.println("D response received");
            bool D = doc["D"].as<bool>();
            if (D) {
              Serial.println("Motion Detected!");
              digitalWrite(ledPin, HIGH);
              lastMotion = true;
            } else {
              Serial.println("No Motion");
              digitalWrite(ledPin, LOW);
              lastMotion = false;
              hasUltrasonic = false;
            }
            break;
          }

        case 'U':
          float U = doc["U"].as<float>();
          Serial.print(F("Distance -> "));
          Serial.print(U);
          Serial.println(F(" cm"));
          lastUltrasonic = U;
          hasUltrasonic = true;
          lastUltrasonicTime = millis();
          break;

        default:
          Serial.println("Unknown packet");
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

void ISR1() {
  prevModeSelected = modeSelected;
  modeSelected = '1';
}

void ISR2() {
  modeSelected = '2';
}

void ISR3() {
  prevModeSelected = modeSelected;
  modeSelected = '3';
}
