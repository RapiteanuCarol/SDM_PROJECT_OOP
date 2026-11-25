#include "SenzorUmiditate.h"
#include <cmath>

SenzorUmiditate::SenzorUmiditate(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "%", pragCritic_, timpRaspunsMs_) {}

SenzorUmiditate::SenzorUmiditate(const SenzorUmiditate& other)
    : Senzor(other) {}

SenzorUmiditate& SenzorUmiditate::operator=(const SenzorUmiditate& other) {
    if (this != &other) {
        Senzor::operator=(other);
    }
    return *this;
}

SenzorUmiditate::~SenzorUmiditate() {
    std::cout << "[LOG] Destructor SenzorUmiditate apelat.\n";
}

void SenzorUmiditate::actualizeazaValoare(double valoareNoua) {
    valoareCurenta = valoareNoua;
}

bool SenzorUmiditate::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorUmiditate::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Umiditatea din habitaclu este in parametri normali.";
    }

    return "ATENTIE VOCAL: Umiditatea din habitaclu a ajuns la " +
           std::to_string(static_cast<int>(valoareCurenta)) +
           "%. Conditiile din habitaclu necesita ajustarea climatizarii.";
}

double SenzorUmiditate::calculeazaPunctDeRoua(double tempCelsius, double umiditateProcent) {
    const double umiditateSigura = (umiditateProcent < 1.0) ? 1.0 : umiditateProcent;
    const double a = 17.625;
    const double b = 243.04;
    const double alfa = ((a * tempCelsius) / (b + tempCelsius)) + std::log(umiditateSigura / 100.0);
    return (b * alfa) / (a - alfa);
}

double SenzorUmiditate::getPunctDeRouaCurent(const SenzorTemperatura& senzorTemp) const {
    return calculeazaPunctDeRoua(senzorTemp.getValoareCurenta(), valoareCurenta);
}

bool SenzorUmiditate::areRiscDeCondens(const SenzorTemperatura& senzorTemp) const {
    if (!esteActiv || !senzorTemp.getEsteActiv()) {
        return false;
    }
    const double tempCurenta = senzorTemp.getValoareCurenta();
    const double punctRoua = getPunctDeRouaCurent(senzorTemp);
    return (tempCurenta - punctRoua) <= 3.0;
}

std::string SenzorUmiditate::genereazaSfatMicroclimat(const SenzorTemperatura& senzorTemp) const {
    if (areRiscDeCondens(senzorTemp)) {
        const int punctRouaInt = static_cast<int>(std::round(getPunctDeRouaCurent(senzorTemp)));
        return "ATENTIE VOCAL (Fuziune T&H): Punctul de roua este " +
               std::to_string(punctRouaInt) +
               " grade. Exista conditii favorabile aburirii geamurilor! Porneste dezaburirea.";
    }
    if (esteInStareCritica() || senzorTemp.esteInStareCritica()) {
        return "ATENTIE VOCAL (Microclimat): Conditiile din habitaclu necesita ajustarea climatizarii.";
    }
    return "Microclimatul din habitaclu este optim.";
}