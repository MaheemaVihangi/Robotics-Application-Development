#include <EEPROM.h>
#include <LiquidCrystal.h>

LiquidCrystal lcd(2, 3, 4, 5, 6, 7);

#define TEMP_SENSOR_PIN A0
#define BTN_SET A3
#define BTN_UP A4
#define BTN_DOWN A5
#define HEATER_PIN 9
#define BUZZER_PIN 13


float R1 = 10000;
float c1 = 0.001129148, c2 = 0.000127125, c3 = 0.0000000876741; 


float minTemp = 30.5;
float maxTemp = 39.5;
float currentTemp = 0;

int heatPower = 0;
int mode = 0;
bool setFlag = false;
bool flash = false;

void setup() {
  pinMode(TEMP_SENSOR_PIN, INPUT);
  pinMode(BTN_SET, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(HEATER_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("   Welcome To   ");
  lcd.setCursor(0, 1);
  lcd.print("   Mug Heater   ");

  if (EEPROM.read(0) != 0) {
    EEPROM.put(10, minTemp);
    EEPROM.put(15, maxTemp);
    EEPROM.write(0, 0);
  }
  EEPROM.get(10, minTemp);
  EEPROM.get(15, maxTemp);

  delay(2000);
  lcd.clear();
}

void loop() {
  currentTemp = readTemperature();
  heatPower = calculateHeatPower(currentTemp, minTemp, maxTemp);

  controlHeater(currentTemp);
  controlBuzzer(currentTemp);

  handleButtons();
  displayLCD();

  delay(1);
  digitalWrite(BUZZER_PIN, LOW);
}

float readTemperature() {
  long adcSum = 0;
  for (int i = 0; i < 100; i++) {
    adcSum += analogRead(TEMP_SENSOR_PIN);
    delay(1);
  }
  adcSum /= 100;
  float resistance = R1 * (1023.0 / (float)adcSum - 1.0);
  float logR = log(resistance);
  float tempK = 1.0 / (c1 + c2 * logR + c3 * logR * logR * logR);
  return tempK - 273.15;
}

int calculateHeatPower(float temp, float minT, float maxT) {
  int tempVal = temp * 10;
  int minVal = minT * 10;
  int maxVal = maxT * 10;
  int power = map(tempVal, minVal, maxVal, 0, 100);
  power = constrain(power, 0, 100);
  return power;
}

void controlHeater(float temp) {
  if (temp < minTemp) {
    digitalWrite(HEATER_PIN, LOW);
  } else {
    analogWrite(HEATER_PIN, (heatPower * 2) + 55);
  }
}

void controlBuzzer(float temp) {
  if (temp > maxTemp) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
  }
}

void handleButtons() {
  if (digitalRead(BTN_SET) == LOW) {
    digitalWrite(BUZZER_PIN, HIGH);
    if (!setFlag) {
      mode = (mode + 1) % 3;
      flash = 0;
      setFlag = true;
      delay(200);
    }
  } else {
    setFlag = false;
  }

  if (digitalRead(BTN_UP) == LOW) {
    digitalWrite(BUZZER_PIN, HIGH);
    adjustTemperature(0.1);
    delay(10);
  }

  if (digitalRead(BTN_DOWN) == LOW) {
    digitalWrite(BUZZER_PIN, HIGH);
    adjustTemperature(-0.1);
    delay(10);
  }
}

void adjustTemperature(float delta) {
  if (mode == 1) {
    minTemp += delta;
    EEPROM.put(10, minTemp);
  } else if (mode == 2) {
    maxTemp += delta;
    EEPROM.put(15, maxTemp);
  }
}

void displayLCD() {
  lcd.setCursor(0, 0);

  if (mode == 0) {
    lcd.print("  Temp: ");
    lcd.print(currentTemp, 1);
    lcd.write(223);
    lcd.print("C   ");

    lcd.setCursor(0, 1);
    lcd.print("  Heating:");
    if (heatPower < 100) lcd.print(" ");
    lcd.print(heatPower);
    lcd.print("%   ");
  } else {
    lcd.print("  Setting Mode  ");
    lcd.setCursor(0, 1);
    lcd.print("L:");
    if (mode == 1 && flash) lcd.print("    ");
    else lcd.print(minTemp, 1);
    lcd.print("C  ");

    lcd.setCursor(9, 1);
    lcd.print("H:");
    if (mode == 2 && flash) lcd.print("    ");
    else lcd.print(maxTemp, 1);
    lcd.print("C  ");
  }

  if (mode > 0) flash = !flash;
}
