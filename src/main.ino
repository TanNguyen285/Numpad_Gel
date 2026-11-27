
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "keypad.h"

// ================= CONFIG =================

#define LCD_SDA 13
#define LCD_SCL 12

#define LED_GREEN_PIN 41
#define LED_RED_PIN   40

#define SERIAL_BAUD 115200

#define MAX_DIGITS 8
#define CORRECT_PASSWORD "11111"

// Debug riêng nút *
#define DEBUG_VOLTAGE 1
#define ADC_INTERVAL_MS 100

#define STAR_PIN_INDEX 10
#define STAR_LOW_THRESHOLD 500
#define STAR_HIGH_THRESHOLD 1800

// ==========================================

LiquidCrystal_I2C lcd(0x27, 16, 2);
SmartKeypad keypad;

char passwordInput[MAX_DIGITS + 1];
uint8_t passwordLen = 0;

// ================= LED =================

void setLedStatus(bool isCorrect) {
    digitalWrite(LED_GREEN_PIN, isCorrect ? HIGH : LOW);
    digitalWrite(LED_RED_PIN, isCorrect ? LOW : HIGH);
}

void clearLeds() {
    digitalWrite(LED_GREEN_PIN, LOW);
    digitalWrite(LED_RED_PIN, LOW);
}

// ================= LCD =================

void lcdShowHeader() {
    lcd.setCursor(0, 0);
    lcd.print("Password:       ");
}

void lcdShowInput() {
    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print(passwordInput);
}

void resetInput() {
    passwordLen = 0;
    passwordInput[0] = '\0';
    lcdShowInput();
}

// ================= SETUP =================

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(200);

    pinMode(LED_GREEN_PIN, OUTPUT);
    pinMode(LED_RED_PIN, OUTPUT);
    clearLeds();

    Wire.begin(LCD_SDA, LCD_SCL);

    lcd.init();
    lcd.backlight();

    lcdShowHeader();
    resetInput();

    // pressDelta, releaseDelta, peakDecay, gapMs
    keypad.setParams(100, 50, 0.8f, 40);

    keypad.addPin(4,  '1');
    keypad.addPin(5,  '2');
    keypad.addPin(6,  '3');
    keypad.addPin(7,  '4');
    keypad.addPin(15, '5');
    keypad.addPin(16, '6');
    keypad.addPin(17, '7');
    keypad.addPin(18, '8');
    keypad.addPin(8,  '9');
    keypad.addPin(11, '0');
    keypad.addPin(3,  '*');
    keypad.addPin(10, '#');

    keypad.begin();

    Serial.println();
    Serial.println("================================");
    Serial.println(" ESP32-S3 SMART KEYPAD STARTED");
    Serial.println(" Monitoring: GPIO9 - KEY *");
    Serial.println("================================");

    Serial.println("Waiting for input...");
}

// ================= KEYPAD TASK =================

void keypadTask() {
    char key = keypad.getKey();

    if (key == 0) return;

    Serial.print("[BUTTON] ");
    Serial.print(key);
    Serial.print(" pressed | Voltage: ");
    Serial.print(keypad.getLastKeyMV());
    Serial.print(" mV | Change: -");
    Serial.print(keypad.getLastKeyDeltaMV());
    Serial.println(" mV");

    // Xac nhan mat khau
    if (key == '#') {

        if (strcmp(passwordInput, CORRECT_PASSWORD) == 0) {
            Serial.println("[PASSWORD] CORRECT");
            setLedStatus(true);

            lcd.setCursor(0, 1);
            lcd.print("CORRECT!        ");
        }
        else {
            Serial.println("[PASSWORD] WRONG");
            setLedStatus(false);

            lcd.setCursor(0, 1);
            lcd.print("WRONG!          ");
        }

        delay(2000);

        clearLeds();
        resetInput();

        Serial.println("[SYSTEM] Input reset");
        return;
    }

    // Xoa ky tu
    if (key == '*') {

        clearLeds();

        if (passwordLen > 0) {
            passwordLen--;

            passwordInput[passwordLen] = '\0';

            lcdShowInput();

            Serial.print("[PASSWORD] Delete | Current: ");
            Serial.println(passwordInput);
        }
        else {
            resetInput();
            lcdShowHeader();

            Serial.println("[PASSWORD] Reset all");
        }

        return;
    }

    // Nhap so
    if (passwordLen >= MAX_DIGITS) {
        resetInput();
        Serial.println("[PASSWORD] Maximum digits reached");
    }

    passwordInput[passwordLen++] = key;
    passwordInput[passwordLen] = '\0';

    Serial.print("[PASSWORD] Current: ");
    Serial.println(passwordInput);

    lcdShowInput();
}

// ================= ADC DEBUG TASK =================

void adcTask() {

#if DEBUG_VOLTAGE

    static uint32_t lastPrint = 0;

    uint32_t now = millis();

    if (now - lastPrint < ADC_INTERVAL_MS) return;

    lastPrint = now;

    // Doc ADC GPIO9 - phim *
    int mvStar = keypad.getFilteredMV(STAR_PIN_INDEX);

    // Phan loai dien ap
    const char* voltageState;

    if (mvStar <= STAR_LOW_THRESHOLD) {
        voltageState = "LOW";
    }
    else if (mvStar >= STAR_HIGH_THRESHOLD) {
        voltageState = "HIGH";
    }
    else {
        voltageState = "MID";
    }

    bool connected = (mvStar >= STAR_HIGH_THRESHOLD);

    Serial.print("[STAR GPIO9] ");
    Serial.print(mvStar);
    Serial.print(" mV");

    Serial.print(" | Voltage: ");
    Serial.print(voltageState);

    Serial.print(" | State: ");
    Serial.println(connected ? "CONNECTED" : "DISCONNECTED");

#endif
}

// ================= LOOP =================

void loop() {
    keypadTask();
    adcTask();
}
