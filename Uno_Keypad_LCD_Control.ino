#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Wire.h>
#define SIG_MODE2 9   //ISR2 -> mode '2'
#define SIG_MODE1 10  //ISR1 -> mode '1'
#define SIG_MODE3 11  //ISR3 -> mode '3'

LiquidCrystal_I2C lcd(0x3F, 20, 4);

const byte ROWS = 4;
const byte COLS = 3;

const char keys[ROWS][COLS] = {
  { '1', '2', '3' },
  { '4', '5', '6' },
  { '7', '8', '9' },
  { '*', '0', '#' }
};

const byte rowPins[ROWS] = { 5, 4, 3, 2 };
const byte colPins[COLS] = { 6, 7, 8 };

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

char enteredPIN[7];
const char correctPIN[] = "123456";
char modeSelected = '\0';
char outBuffer[64];

bool isPinEntered = false;
bool isModeSelected = false;

void showStartupMessage() {
  lcd.clear();
  lcd.clear();
  lcd.setCursor(5, 1);
  lcd.print("WELCOME");

  lcd.setCursor(3, 2);
  lcd.print("Smart System");
  delay(200);

  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print(F("Input PIN"));
  delay(200);
}

void inputSecretCode(char* result) {
  byte i = 0;

  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("ENTER PIN");

  lcd.setCursor(1, 1);
  lcd.print("[ _ _ _ _ _ _ ]");

  lcd.setCursor(0, 2);
  lcd.print("PIN: ");

  lcd.setCursor(0, 3);
  lcd.print("6 Digits Required");

  while (i < 6) {
    char key = keypad.getKey();
    if (key >= '0' && key <= '9') {
      result[i] = key;

      // كل خانة بينها 2 مسافات
      lcd.setCursor(3 + (i * 2), 1);
      lcd.print('*');

      i++;
    }
  }

  result[6] = '\0';
}

void showUnlockMessage() {
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print(F("Unlocked!"));
}

void showLockMessage() {
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print(F("Locked!"));
}

char inputModeSelection() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Select Mode:");

  lcd.setCursor(0, 1);
  lcd.print("1: Monitor");

  lcd.setCursor(0, 2);
  lcd.print("2: Security");

  lcd.setCursor(0, 3);
  lcd.print("3: Manual");

  char result = '\0';

  while (result == '\0') {
    char key = keypad.getKey();
    if (key >= '1' && key <= '3') {
      result = key;
    }
  }

  return result;
}

void handleMode(char mode) {
  lcd.clear();
  lcd.setCursor(0, 0);

  lcd.clear();

  switch (mode) {
    case '1':
      lcd.setCursor(0, 0);
      lcd.print(F("Mode Selected:"));

      lcd.setCursor(0, 1);
      lcd.print(F("Monitor Mode"));

      lcd.setCursor(0, 2);
      lcd.print(F("System Running..."));

      lcd.setCursor(0, 3);
      lcd.print(F("Press 0 For Back"));
      break;

    case '2':
      lcd.setCursor(0, 0);
      lcd.print(F("Mode Selected:"));

      lcd.setCursor(0, 1);
      lcd.print(F("Security Mode"));

      lcd.setCursor(0, 2);
      lcd.print(F("Sensors Active"));

      lcd.setCursor(0, 3);
      lcd.print(F("Press 0 For Back"));
      break;

    case '3':
      lcd.setCursor(0, 0);
      lcd.print(F("Mode Selected:"));

      lcd.setCursor(0, 1);
      lcd.print(F("Manual Mode"));

      lcd.setCursor(0, 2);
      lcd.print(F("User Control"));

      lcd.setCursor(0, 3);
      lcd.print(F("Press 0 For Back"));
      break;
  }
}

void sendModeSignal(char mode) {
  switch (mode) {
    case '1':
      Serial.print("mode: ");
      Serial.println(mode);
      digitalWrite(SIG_MODE1, HIGH);
      delay(50);
      digitalWrite(SIG_MODE1, LOW);
      break;

    case '2':
      Serial.print("mode: ");
      Serial.println(mode);
      digitalWrite(SIG_MODE2, HIGH);
      delay(50);
      digitalWrite(SIG_MODE2, LOW);
      break;

    case '3':
      Serial.print("mode: ");
      Serial.println(mode);
      digitalWrite(SIG_MODE3, HIGH);
      delay(50);
      digitalWrite(SIG_MODE3, LOW);
      break;
  }
}

void setup() {
  pinMode(SIG_MODE1, OUTPUT);
  pinMode(SIG_MODE2, OUTPUT);
  pinMode(SIG_MODE3, OUTPUT);

  digitalWrite(SIG_MODE1, LOW);
  digitalWrite(SIG_MODE2, LOW);
  digitalWrite(SIG_MODE3, LOW);
  Serial.begin(9600);

  Serial.println("Before Wire");
  Wire.begin();
  Serial.println("After Wire");

  Serial.println("Before LCD");
  lcd.init();
  Serial.println("After LCD");

  lcd.backlight();
}

void loop() {
  if (!isPinEntered) {
    inputSecretCode(enteredPIN);
    if (strcmp(enteredPIN, correctPIN) == 0) {
      showUnlockMessage();
      isPinEntered = true;
      isModeSelected = false;
    } else {
      showLockMessage();
      isPinEntered = false;
    }
    return;
  }

  if (!isModeSelected) {
    modeSelected = inputModeSelection();
    if (modeSelected >= '1' && modeSelected <= '3') {
      sendModeSignal(modeSelected);
      isModeSelected = true;
      handleMode(modeSelected);
    }
    return;
  }

  switch (modeSelected) {
    case '1':
      break;

    case '2':

    case '3':
      break;
  }

  while (true) {
    char key = keypad.getKey();
    if (key == '0') {
      isPinEntered = false;
      break;
    }
  }
}