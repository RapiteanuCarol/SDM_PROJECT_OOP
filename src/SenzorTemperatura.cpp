#include "SenzorTemperatura.h"

SenzorTemperatura::SenzorTemperatura(int id_, const std::string& nume_, double pragCritic_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "°C", pragCritic_, timpRaspunsMs_), temperaturaAnterioara(0.0) {}

SenzorTemperatura::SenzorTemperatura(const SenzorTemperatura& other)
    : Senzor(other), temperaturaAnterioara(other.temperaturaAnterioara) {}

SenzorTemperatura& SenzorTemperatura::operator=(const SenzorTemperatura& other) {
    if (this != &other) {
        Senzor::operator=(other);
        temperaturaAnterioara = other.temperaturaAnterioara;
    }
    return *this;
}

SenzorTemperatura::~SenzorTemperatura() {
    std::cout << "[LOG] Destructor SenzorTemperatura apelat.\n";
}

void SenzorTemperatura::actualizeazaValoare(double valoareNoua) {
    temperaturaAnterioara = valoareCurenta;
    valoareCurenta = valoareNoua;
}

bool SenzorTemperatura::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorTemperatura::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Temperatura din habitaclu este in parametri normali.";
    }

    return "ATENTIE VOCAL: Temperatura in habitaclu a depasit " +
           std::to_string(static_cast<int>(valoareCurenta)) +
           " grade. Efect de sera detectat, monteaza parasolarul.";
}

double SenzorTemperatura::getVariatieTemperatura() const {
    return valoareCurenta - temperaturaAnterioara;
}