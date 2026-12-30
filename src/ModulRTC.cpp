#include "ModulRTC.h"
#include <iomanip>
#include <sstream>

ModulRTC::ModulRTC(int id_, const std::string& nume_, double pragZileRevizie_,
                   double vibratieReferinta_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "zile", pragZileRevizie_, timpRaspunsMs_),
      dataCurenta("2026-12-03"),
      oraCurenta("10:00:00"),
      vibratieReferintaInitiala(vibratieReferinta_) {}

ModulRTC::ModulRTC(const ModulRTC& other)
    : Senzor(other),
      dataCurenta(other.dataCurenta),
      oraCurenta(other.oraCurenta),
      vibratieReferintaInitiala(other.vibratieReferintaInitiala) {}

ModulRTC& ModulRTC::operator=(const ModulRTC& other) {
    if (this != &other) {
        Senzor::operator=(other);
        dataCurenta = other.dataCurenta;
        oraCurenta = other.oraCurenta;
        vibratieReferintaInitiala = other.vibratieReferintaInitiala;
    }
    return *this;
}

ModulRTC::~ModulRTC() {
    std::cout << "[LOG] Destructor ModulRTC apelat.\n";
}

void ModulRTC::actualizeazaValoare(double valoareNoua) {
    valoareCurenta = valoareNoua;
}

void ModulRTC::actualizeazaTimpSiUzura(const std::string& dataNoua, const std::string& oraNoua, double zileDeLaRevizie) {
    dataCurenta = dataNoua;
    oraCurenta = oraNoua;
    valoareCurenta = zileDeLaRevizie;
}

bool ModulRTC::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string ModulRTC::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Intervalul de timp pana la urmatoarea revizie este in parametri normali.";
    }

    return "ATENTIE VOCAL (RTC): Au trecut " +
           std::to_string(static_cast<int>(valoareCurenta)) +
           " zile de la ultima revizie! Programeaza o verificare tehnica periodica.";
}

const std::string& ModulRTC::getDataCurenta() const {
    return dataCurenta;
}

const std::string& ModulRTC::getOraCurenta() const {
    return oraCurenta;
}

std::string ModulRTC::genereazaTimestamp() const {
    return "[" + dataCurenta + " " + oraCurenta + "]";
}

double ModulRTC::getVibratieReferintaInitiala() const {
    return vibratieReferintaInitiala;
}

std::string ModulRTC::analizeazaImbatranireComponente(const SenzorIMU& imu) const {
    if (!esteActiv || !imu.getEsteActiv()) {
        return "Analiza imbatranirii componentelor este dezactivata.";
    }

    const double vibratieCurenta = imu.getValoareCurenta();
    const double referintaSigura = (vibratieReferintaInitiala > 0.001) ? vibratieReferintaInitiala : 0.08;
    const double crestereProcentuala = ((vibratieCurenta - referintaSigura) / referintaSigura) * 100.0;

    // Daca au trecut peste 180 de zile si vibratiile de baza au crescut cu cel putin 50% fata de referinta
    if (valoareCurenta >= 180.0 && crestereProcentuala >= 50.0) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(0) << crestereProcentuala;
        return "ATENTIE VOCAL (Fuziune RTC + IMU) " + genereazaTimestamp() +
               ": Vibratiile de baza au crescut cu " + oss.str() +
               "% in ultimele " + std::to_string(static_cast<int>(valoareCurenta)) +
               " zile. Se recomanda verificarea amortizoarelor si a tampoanelor motor.";
    }

    if (esteInStareCritica()) {
        return genereazaMesajVocal();
    }

    return "INFO (Fuziune RTC + IMU) " + genereazaTimestamp() +
           ": Nivelul de uzura in timp al componentelor este in limite normale.";
}