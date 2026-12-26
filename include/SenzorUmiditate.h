#ifndef SENZOR_UMIDITATE_H
#define SENZOR_UMIDITATE_H

#include "Senzor.h"
#include "SenzorTemperatura.h"
#include <cstdint>

class SenzorUmiditate : public Senzor {
public:
    // Acelasi cip fizic SHT31 (0x44) ca SenzorTemperatura (pentru test temporar cu CJMCU-680: 0x77, ±3% RH)
    static constexpr uint8_t ADRESA_I2C_DEFAULT = 0x44;
    static constexpr double PRECIZIE_RH = 2.0;
    static constexpr double UMIDITATE_MIN = 0.0;
    static constexpr double UMIDITATE_MAX = 100.0;
    static constexpr double MARGINE_CONDENS_DEFAULT_C = 2.0;

public:
    SenzorUmiditate(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_ = 1000);
    SenzorUmiditate(const SenzorUmiditate& other);
    SenzorUmiditate& operator=(const SenzorUmiditate& other);
    ~SenzorUmiditate() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    // Formula Magnus-Tetens pentru calculul punctului de roua
    static double calculeazaPunctDeRoua(double tempCelsius, double umiditateProcent);

    // Fuziune intre 2 senzori: Umiditate + Temperatura -> Risc de condens
    double getPunctDeRouaCurent(const SenzorTemperatura& senzorTemp) const;
    bool areRiscDeCondens(const SenzorTemperatura& senzorTemp,
                          double margineCelsius = MARGINE_CONDENS_DEFAULT_C) const;
    std::string genereazaSfatMicroclimat(const SenzorTemperatura& senzorTemp) const;
};

#endif