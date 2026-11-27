#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "keypad.h"   // keypad.h (bản mới) + filter.h (giữ nguyên) cùng thư mục

// ================= CONFIG =================

#define LCD_SDA 13
#define LCD_SCL 12

#define SERIAL_BAUD 9600

// Quá số ký tự này thì reset màn hình
#define MAX_DIGITS 8

// In điện áp debug của phím đầu tiên (GPIO 1). Đặt 0 để tắt.
#define DEBUG_VOLTAGE 1
#define ADC_INTERVAL_MS 50
#define VOLTAGE_CHANGE_THRESHOLD 250

// ==========================================

LiquidCrystal_I2C lcd(0x27, 16, 2);
SmartKeypad keypad;

char passwordInput[MAX_DIGITS + 1];
uint8_t passwordLen = 0;

int lastPrintedMV = -1;
uint32_t lastADCRead = 0;

// ================= LCD =================

void lcdShowHeader() {
    lcd.setCursor(0, 0);
    lcd.print("Password:       ");
}

void lcdShowInput() {
    lcd.setCursor(0, 1);
    lcd.print("                ");          // xóa dòng 2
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

    Wire.begin(LCD_SDA, LCD_SCL);

    lcd.init();
    lcd.backlight();
    lcdShowHeader();
    resetInput();

    // pressDelta, releaseDelta, peakDecay (mV/ms), gapMs
    keypad.setParams(250, 120, 0.8f, 40);

    keypad.addPin(4,  '1');
    keypad.addPin(5,  '2');
    keypad.addPin(6,  '3');
    keypad.addPin(7,  '4');
    keypad.addPin(15,  '5');
    keypad.addPin(16,  '6');
    keypad.addPin(17,  '7');
    keypad.addPin(18, '8');
    keypad.addPin(8, '9');
    keypad.addPin(11, '0');
    keypad.addPin(9, '*');
    keypad.addPin(10, '#');
    keypad.begin();

    Serial.println("ESP32-S3 Keypad Started");

    lastADCRead = millis();
}

// ================= KEYPAD TASK =================

void keypadTask() {
    char key = keypad.getKey();
    if (key == 0) return;

    Serial.print("Key pressed: ");
    Serial.println(key);

    // Đã đủ MAX_DIGITS ký tự mà còn ấn tiếp -> reset màn hình,
    // ký tự vừa ấn trở thành ký tự đầu tiên của lần nhập mới
    if (passwordLen >= MAX_DIGITS) {
        passwordLen = 0;
        passwordInput[0] = '\0';
        Serial.println("Qua 8 so -> reset man hinh");
    }

    passwordInput[passwordLen++] = key;
    passwordInput[passwordLen] = '\0';

    lcdShowInput();
}

// ================= ADC DEBUG TASK =================

void adcTask() {
#if DEBUG_VOLTAGE
    uint32_t now = millis();
    if ((uint32_t)(now - lastADCRead) < ADC_INTERVAL_MS) return;
    lastADCRead = now;

    int currentMV = keypad.getFilteredMV(0);

    if (lastPrintedMV < 0 ||
        abs(currentMV - lastPrintedMV) >= VOLTAGE_CHANGE_THRESHOLD) {

        Serial.print("GPIO1 Voltage: ");
        Serial.print(currentMV);
        Serial.print(" mV (");
        Serial.print(currentMV / 1000.0, 3);
        Serial.println(" V)");

        lastPrintedMV = currentMV;
    }
#endif
}

// ================= LOOP =================

void loop() {
    keypadTask();
    adcTask();
}