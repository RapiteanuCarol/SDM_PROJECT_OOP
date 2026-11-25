#ifndef SENZOR_TEMPERATURA_H
#define SENZOR_TEMPERATURA_H

#include "Senzor.h"

class SenzorTemperatura : public Senzor {
private:
    double temperaturaAnterioara;

public:
    SenzorTemperatura(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_ = 2000);
    SenzorTemperatura(const SenzorTemperatura& other);
    SenzorTemperatura& operator=(const SenzorTemperatura& other);
    ~SenzorTemperatura() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    double getVariatieTemperatura() const;
};

#endif