#include "SenzorUmiditate.h"
#include <cmath>

SenzorUmiditate::SenzorUmiditate(int id_,
                                 const std::string& nume_,
                                 double pragCritic_,
                                 int timpRaspunsMs_)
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
    if (!esteActiv || !std::isfinite(valoareNoua)) {
        return;
    }

    if (valoareNoua < UMIDITATE_MIN) {
        valoareNoua = UMIDITATE_MIN;
    }
    if (valoareNoua > UMIDITATE_MAX) {
        valoareNoua = UMIDITATE_MAX;
    }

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

    const int umidInt = static_cast<int>(std::round(valoareCurenta));
    return "ATENTIE VOCAL: Umiditatea din habitaclu a ajuns la " +
           std::to_string(umidInt) +
           "%. Conditiile din habitaclu necesita ajustarea climatizarii.";
}

double SenzorUmiditate::calculeazaPunctDeRoua(double tempCelsius, double umiditateProcent) {
    if (!std::isfinite(tempCelsius) || !std::isfinite(umiditateProcent) || tempCelsius <= -243.0) {
        return 0.0;
    }

    double umiditateSigura = umiditateProcent;
    if (umiditateSigura < 0.1) {
        umiditateSigura = 0.1;
    }
    if (umiditateSigura > 100.0) {
        umiditateSigura = 100.0;
    }

    const double a = 17.625;
    const double b = 243.04;
    const double alfa = ((a * tempCelsius) / (b + tempCelsius)) + std::log(umiditateSigura / 100.0);
    return (b * alfa) / (a - alfa);
}

double SenzorUmiditate::getPunctDeRouaCurent(const SenzorTemperatura& senzorTemp) const {
    return calculeazaPunctDeRoua(senzorTemp.getValoareCurenta(), valoareCurenta);
}

bool SenzorUmiditate::areRiscDeCondens(const SenzorTemperatura& senzorTemp,
                                       double margineCelsius) const {
    if (!esteActiv || !senzorTemp.getEsteActiv()) {
        return false;
    }
    const double tempCurenta = senzorTemp.getValoareCurenta();
    const double punctRoua = getPunctDeRouaCurent(senzorTemp);
    return (tempCurenta - punctRoua) <= margineCelsius;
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