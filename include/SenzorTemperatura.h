#ifndef SENZOR_TEMPERATURA_H
#define SENZOR_TEMPERATURA_H

#include "Senzor.h"
#include <cstdint>

class SenzorTemperatura : public Senzor {
public:
    // Specificatii finale: Sensirion SHT31 (pentru test temporar cu CJMCU-680)
    static constexpr uint8_t ADRESA_I2C_DEFAULT = 0x44; // 0x45 daca pinul ADDR este la 3.3V
    static constexpr double PRECIZIE_C = 0.2;
    static constexpr double TEMP_MIN_C = -40.0;
    static constexpr double TEMP_MAX_C = 125.0;

private:
    double temperaturaAnterioara;
    bool arePrimaCitire;

public:
    // timpRaspunsMs_ reprezinta aici intervalul de esantionare (citirea SHT31 dureaza ~15 ms)
    SenzorTemperatura(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_ = 1000);
    SenzorTemperatura(const SenzorTemperatura& other);
    SenzorTemperatura& operator=(const SenzorTemperatura& other);
    ~SenzorTemperatura() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    double getVariatieTemperatura() const;
};

#endif