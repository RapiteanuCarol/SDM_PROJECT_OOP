#include "SenzorTemperatura.h"
#include <cmath>

SenzorTemperatura::SenzorTemperatura(int id_,
                                     const std::string& nume_,
                                     double pragCritic_,
                                     int timpRaspunsMs_)
    : Senzor(id_, nume_, "°C", pragCritic_, timpRaspunsMs_),
      temperaturaAnterioara(0.0),
      arePrimaCitire(false) {}

SenzorTemperatura::SenzorTemperatura(const SenzorTemperatura& other)
    : Senzor(other),
      temperaturaAnterioara(other.temperaturaAnterioara),
      arePrimaCitire(other.arePrimaCitire) {}

SenzorTemperatura& SenzorTemperatura::operator=(const SenzorTemperatura& other) {
    if (this != &other) {
        Senzor::operator=(other);
        temperaturaAnterioara = other.temperaturaAnterioara;
        arePrimaCitire = other.arePrimaCitire;
    }
    return *this;
}

SenzorTemperatura::~SenzorTemperatura() {
    std::cout << "[LOG] Destructor SenzorTemperatura apelat.\n";
}

void SenzorTemperatura::actualizeazaValoare(double valoareNoua) {
    if (!esteActiv || !std::isfinite(valoareNoua) ||
        valoareNoua < TEMP_MIN_C || valoareNoua > TEMP_MAX_C) {
        return;
    }

    if (!arePrimaCitire) {
        temperaturaAnterioara = valoareNoua;
        valoareCurenta = valoareNoua;
        arePrimaCitire = true;
        return;
    }

    temperaturaAnterioara = valoareCurenta;
    valoareCurenta = valoareNoua;
}

bool SenzorTemperatura::esteInStareCritica() const {
    if (!esteActiv || !arePrimaCitire) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorTemperatura::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Temperatura din habitaclu este in parametri normali.";
    }

    const int tempInt = static_cast<int>(std::round(valoareCurenta));
    return "ATENTIE VOCAL: Temperatura in habitaclu a depasit " +
           std::to_string(tempInt) +
           " grade. Efect de sera detectat, monteaza parasolarul.";
}

double SenzorTemperatura::getVariatieTemperatura() const {
    if (!arePrimaCitire) {
        return 0.0;
    }
    return valoareCurenta - temperaturaAnterioara;
}