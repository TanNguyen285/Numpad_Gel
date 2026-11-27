
#ifndef FILTER_H
#define FILTER_H

#include <Arduino.h>

class AnalogFilter {
private:
    uint8_t pin;

    int32_t mvFilt;
    int32_t mvElastic;

    bool daKhoiTao;

    uint8_t emaShift;
    uint8_t soMau;
    uint8_t boMau;
    uint8_t elasticShift;

    // He so quy doi dien ap ADC sang thang cam bien
    // Mac dinh: 3300mV ADC tuong ung 5000mV cam bien
    uint16_t scaleNumerator;
    uint16_t scaleDenominator;

public:
    AnalogFilter(
        uint8_t p,
        int shift = 2,
        int samples = 8,
        int drop = 2,
        int eShift = 3,
        uint16_t scaleNum = 5000,
        uint16_t scaleDen = 3300
    ) {
        pin = p;

        // Gioi han tham so de tranh loi tinh toan
        emaShift = constrain(shift, 1, 15);
        elasticShift = constrain(eShift, 1, 15);

        soMau = constrain(samples, 3, 16);
        boMau = constrain(drop, 0, 7);

        scaleNumerator = scaleNum;
        scaleDenominator = (scaleDen == 0) ? 3300 : scaleDen;

        mvFilt = 0;
        mvElastic = 0;
        daKhoiTao = false;
    }

    // Goi mot lan trong setup()
    void begin() {
        pinMode(pin, INPUT_PULLDOWN);

        analogReadResolution(12);
        analogSetPinAttenuation(pin, ADC_11db);

        daKhoiTao = false;
    }

    // Doc ADC va cap nhat bo loc
    int update() {
        int buf[16];

        // Bo qua 2 lan doc dau de ADC on dinh
        analogReadMilliVolts(pin);
        analogReadMilliVolts(pin);

        // Lay mau ADC
        for (int k = 0; k < soMau; k++) {
            buf[k] = analogReadMilliVolts(pin);
        }

        // Insertion sort tang dan
        for (int a = 1; a < soMau; a++) {
            int key = buf[a];
            int b = a - 1;

            while (b >= 0 && buf[b] > key) {
                buf[b + 1] = buf[b];
                b--;
            }

            buf[b + 1] = key;
        }

        // Loai bo mau bien
        int effectiveDrop = boMau;

        // Dam bao van con it nhat 1 mau
        if (effectiveDrop * 2 >= soMau) {
            effectiveDrop = 0;
        }

        int32_t sum = 0;

        for (int k = effectiveDrop; k < soMau - effectiveDrop; k++) {
            sum += buf[k];
        }

        int validSamples = soMau - 2 * effectiveDrop;

        if (validSamples <= 0) {
            return mvElastic;
        }

        // Trung binh dien ap ADC
        int32_t adcMV = sum / validSamples;

        // Quy doi sang thang dien ap cam bien
        int32_t rawMV =
            ((int64_t)adcMV * scaleNumerator) / scaleDenominator;

        // Khoi tao bo loc
        if (!daKhoiTao) {
            mvFilt = rawMV;
            mvElastic = rawMV;
            daKhoiTao = true;
        }
        else {
            // Tang 1: EMA loc nhieu dien
            int32_t diffEMA = rawMV - mvFilt;
            mvFilt += diffEMA / (1L << emaShift);

            // Tang 2: Loc tre dan hoi gel
            int32_t diffElastic = mvFilt - mvElastic;
            mvElastic += diffElastic / (1L << elasticShift);
        }

        return (int)mvElastic;
    }

    // Lay gia tri sau loc
    long getFiltered() const {
        return mvElastic;
    }

    // Lay gia tri EMA truoc tang loc dan hoi
    long getEMA() const {
        return mvFilt;
    }

    // Reset trang thai bo loc
    void reset() {
        mvFilt = 0;
        mvElastic = 0;
        daKhoiTao = false;
    }
};

#endif
