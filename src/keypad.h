#ifndef SMART_KEYPAD_H
#define SMART_KEYPAD_H

#include <Arduino.h>
#include "filter.h"

class SmartKeypad {
private:
    static const int MAX_PINS = 12;

    uint8_t pins[MAX_PINS];
    char    keys[MAX_PINS];
    AnalogFilter* filters[MAX_PINS];

    bool     pressed[MAX_PINS];
    bool     inited[MAX_PINS];
    float    peak[MAX_PINS];
    float    valley[MAX_PINS];
    uint32_t lastT[MAX_PINS];
    uint32_t lastEvent[MAX_PINS];

    int numPins = 0;
    int32_t lastKeyMV = 0;
    int32_t lastKeyDeltaMV = 0;

    // ---- Tham số tinh chỉnh (đơn vị mV ADC, khớp log của bạn) ----
    int      pressDelta   = 450;   // tụt tối thiểu so với đỉnh => ẤN
    int      releaseDelta = 300;   // tăng tối thiểu so với đáy => NHẢ
    float    peakDecay    = 0.8f;  // mV/ms: đỉnh "rò" xuống; trôi chậm hơn mức này bị bỏ qua
    uint16_t gapMs        = 40;    // chống dội giữa 2 sự kiện của cùng 1 nút

public:
    void setParams(int pDelta, int rDelta, float decay, uint16_t gap) {
        pressDelta = pDelta; releaseDelta = rDelta;
        peakDecay = decay;   gapMs = gap;
    }

    void addPin(uint8_t pin, char keyChar) {
        if (numPins >= MAX_PINS) return;
        pins[numPins] = pin;
        keys[numPins] = keyChar;
        // scale 1:1 (khong nhan 5000/3300), 5 mau, bo 1 mau bien moi dau
        filters[numPins] = new AnalogFilter(pin, 2, 5, 1, 3, 1, 1);
        pressed[numPins] = false;
        inited[numPins] = false;
        peak[numPins] = valley[numPins] = 0;
        lastT[numPins] = lastEvent[numPins] = 0;
        numPins++;
    }

    void begin() {
        analogReadResolution(12);
        for (int i = 0; i < numPins; i++) filters[i]->begin();
    }

    // Trả về phím vừa được ấn (0 nếu không có). Sự kiện nhả xử lý nội bộ.
    char getKey() {
        uint32_t now = millis();
        char key = 0;

        for (int i = 0; i < numPins; i++) {
            filters[i]->update();
            float v = (float)filters[i]->getEMA();   // tầng lọc nhanh

            if (!inited[i]) {
                peak[i] = valley[i] = v;
                lastT[i] = now;
                inited[i] = true;
                continue;
            }

            float dt = (float)(now - lastT[i]);
            lastT[i] = now;

            if (!pressed[i]) {
                // Đỉnh: lên theo tín hiệu ngay, xuống từ từ
                if (v > peak[i]) {
                    peak[i] = v;
                } else {
                    peak[i] -= peakDecay * dt;
                    if (peak[i] < v) peak[i] = v;
                }

                if ((peak[i] - v) >= pressDelta && (now - lastEvent[i]) >= gapMs) {
                    pressed[i] = true;
                    valley[i] = v;
                    lastEvent[i] = now;
                    key = keys[i];
                    lastKeyMV = (int32_t)v;
                    lastKeyDeltaMV = (int32_t)(peak[i] - v);
                }
            } else {
                if (v < valley[i]) valley[i] = v;

                if ((v - valley[i]) >= releaseDelta && (now - lastEvent[i]) >= gapMs) {
                    pressed[i] = false;
                    peak[i] = v;          // đỉnh mới = điểm đang hồi, KHÔNG phải 3.1V
                    lastEvent[i] = now;
                }
            }
        }
        return key;
    }

    long getLastKeyMV() const {
        return lastKeyMV;
    }

    long getLastKeyDeltaMV() const {
        return lastKeyDeltaMV;
    }

    long getFilteredMV(int index) {
        if (index >= 0 && index < numPins) return filters[index]->getEMA();
        return 0;
    }
};

#endif