#include "DesignPatterns.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

std::string prioritateToString(PrioritateAlerta prioritate) {
    switch (prioritate) {
        case PrioritateAlerta::HIGH:   return "HIGH";
        case PrioritateAlerta::MEDIUM: return "MEDIUM";
        case PrioritateAlerta::LOW:    return "LOW";
        case PrioritateAlerta::INFO:
        default:                       return "INFO";
    }
}

std::ostream& operator<<(std::ostream& os, const Alerta& alerta) {
    os << '[' << prioritateToString(alerta.prioritate)
       << " - " << alerta.sursa << "] " << alerta.mesaj;
    return os;
}

// ==================== OBSERVER ====================

IObservatorAlerta::~IObservatorAlerta() = default;

ObservatorConsolaTTS::ObservatorConsolaTTS(bool activ_)
    : activ(activ_) {}

ObservatorConsolaTTS::~ObservatorConsolaTTS() = default;

void ObservatorConsolaTTS::laAlertaEmisa(const Alerta& alerta, double timpSec) {
    if (!activ) {
        return;
    }
    std::cout << "  [Observer TTS t=" << std::fixed << std::setprecision(1)
              << timpSec << "s] " << alerta << "\n";
}

void ObservatorConsolaTTS::setActiv(bool activ_) noexcept {
    activ = activ_;
}

bool ObservatorConsolaTTS::getActiv() const noexcept {
    return activ;
}

ObservatorStatistici::ObservatorStatistici()
    : totalNotificari(0),
      contorPePrioritate(),
      timpUltimaNotificareSec(0.0),
      ultimaSursa("") {}

ObservatorStatistici::~ObservatorStatistici() = default;

void ObservatorStatistici::laAlertaEmisa(const Alerta& alerta, double timpSec) {
    ++totalNotificari;
    ++contorPePrioritate[alerta.prioritate];
    timpUltimaNotificareSec = timpSec;
    ultimaSursa = alerta.sursa;
}

void ObservatorStatistici::reseteaza() {
    totalNotificari = 0;
    contorPePrioritate.clear();
    timpUltimaNotificareSec = 0.0;
    ultimaSursa.clear();
}

void ObservatorStatistici::afiseazaRezumat() const {
    std::cout << "[Observer Statistici] Total notificari: " << totalNotificari
              << " | HIGH: " << getNumarPentruPrioritate(PrioritateAlerta::HIGH)
              << " | MEDIUM: " << getNumarPentruPrioritate(PrioritateAlerta::MEDIUM)
              << " | LOW: " << getNumarPentruPrioritate(PrioritateAlerta::LOW)
              << " | INFO: " << getNumarPentruPrioritate(PrioritateAlerta::INFO);
    if (totalNotificari > 0) {
        std::cout << " | Ultima sursa: " << ultimaSursa
                  << " (t=" << std::fixed << std::setprecision(1)
                  << timpUltimaNotificareSec << "s)";
    }
    std::cout << "\n";
}

std::size_t ObservatorStatistici::getTotalNotificari() const noexcept {
    return totalNotificari;
}

int ObservatorStatistici::getNumarPentruPrioritate(PrioritateAlerta prioritate) const {
    const auto it = contorPePrioritate.find(prioritate);
    return (it != contorPePrioritate.end()) ? it->second : 0;
}

double ObservatorStatistici::getTimpUltimaNotificareSec() const noexcept {
    return timpUltimaNotificareSec;
}

const std::string& ObservatorStatistici::getUltimaSursa() const noexcept {
    return ultimaSursa;
}

// ==================== STRATEGY ====================

IStrategiePrioritizare::~IStrategiePrioritizare() = default;

void IStrategiePrioritizare::sorteaza(std::vector<Alerta>& alerte) const {
    std::stable_sort(alerte.begin(), alerte.end(),
                     [this](const Alerta& a, const Alerta& b) {
                         return calculeazaScorPrioritate(a) > calculeazaScorPrioritate(b);
                     });
}

StrategieSiguranta::~StrategieSiguranta() = default;

std::string StrategieSiguranta::getNume() const {
    return "Siguranta";
}

int StrategieSiguranta::calculeazaScorPrioritate(const Alerta& alerta) const {
    const int baza = static_cast<int>(alerta.prioritate) * 100;
    if (alerta.sursa.find("Polei") != std::string::npos) return baza + 40;
    if (alerta.sursa.find("Meteo") != std::string::npos) return baza + 35;
    if (alerta.sursa == "GPS+IMU")                       return baza + 30;
    if (alerta.sursa == "AQI+WeatherAPI")                return baza + 20;
    if (alerta.sursa == "Microclimat T&H")               return baza + 10;
    if (alerta.sursa == "UV+Lux+Temp")                   return baza + 10;
    if (alerta.sursa == "Microfon FFT")                  return baza + 5;
    if (alerta.sursa == "Iluminat")                      return baza + 5;
    return baza;
}

std::unique_ptr<IStrategiePrioritizare> StrategieSiguranta::cloneaza() const {
    return std::make_unique<StrategieSiguranta>(*this);
}

StrategieConfort::~StrategieConfort() = default;

std::string StrategieConfort::getNume() const {
    return "Confort";
}

int StrategieConfort::calculeazaScorPrioritate(const Alerta& alerta) const {
    // Alertele critice de siguranta (HIGH) raman intotdeauna pe primul loc
    if (alerta.prioritate == PrioritateAlerta::HIGH) {
        const int baza = 300;
        if (alerta.sursa.find("Polei") != std::string::npos) return baza + 40;
        if (alerta.sursa.find("Meteo") != std::string::npos) return baza + 35;
        if (alerta.sursa == "GPS+IMU")                       return baza + 30;
        if (alerta.sursa == "AQI+WeatherAPI")                return baza + 20;
        return baza;
    }

    // Pentru alertele non-critice, confortul habitaclului are prioritate fata de mentenanta
    if (alerta.sursa == "Microclimat T&H") {
        return (alerta.prioritate == PrioritateAlerta::MEDIUM) ? 250 : 190;
    }
    if (alerta.sursa == "UV+Lux+Temp") {
        return (alerta.prioritate == PrioritateAlerta::MEDIUM) ? 245 : 185;
    }
    if (alerta.sursa == "Microfon FFT") {
        return (alerta.prioritate == PrioritateAlerta::MEDIUM) ? 240 : 180;
    }
    if (alerta.sursa == "Iluminat") {
        return 175;
    }
    if (alerta.sursa == "AQI+WeatherAPI") {
        return (alerta.prioritate == PrioritateAlerta::MEDIUM) ? 160 : 110;
    }
    if (alerta.sursa == "GPS+IMU") {
        return (alerta.prioritate == PrioritateAlerta::MEDIUM) ? 150 : 100;
    }
    if (alerta.sursa == "RTC+IMU") {
        return 70;
    }
    return static_cast<int>(alerta.prioritate) * 50;
}

std::unique_ptr<IStrategiePrioritizare> StrategieConfort::cloneaza() const {
    return std::make_unique<StrategieConfort>(*this);
}