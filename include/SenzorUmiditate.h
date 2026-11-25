#ifndef SENZOR_UMIDITATE_H
#define SENZOR_UMIDITATE_H

#include "Senzor.h"
#include "SenzorTemperatura.h"

class SenzorUmiditate : public Senzor {
public:
    SenzorUmiditate(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_ = 2000);
    SenzorUmiditate(const SenzorUmiditate& other);
    SenzorUmiditate& operator=(const SenzorUmiditate& other);
    ~SenzorUmiditate() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    // Functie statica (formula Magnus-Tetens) pentru calculul punctului de roua
    static double calculeazaPunctDeRoua(double tempCelsius, double umiditateProcent);

    // Fuziune intre 2 senzori: Umiditate + Temperatura -> Risc de condens
    double getPunctDeRouaCurent(const SenzorTemperatura& senzorTemp) const;
    bool areRiscDeCondens(const SenzorTemperatura& senzorTemp) const;
    std::string genereazaSfatMicroclimat(const SenzorTemperatura& senzorTemp) const;
};

#endif