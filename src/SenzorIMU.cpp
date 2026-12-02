#include "SenzorIMU.h"
#include <iomanip>
#include <sstream>

SenzorIMU::SenzorIMU(int id_, const std::string& nume_, double pragCriticVibratii_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "g", pragCriticVibratii_, timpRaspunsMs_),
      acceleratieLongitudinala(0.0),
      vitezaUnghiulara(0.0) {}

SenzorIMU::SenzorIMU(const SenzorIMU& other)
    : Senzor(other),
      acceleratieLongitudinala(other.acceleratieLongitudinala),
      vitezaUnghiulara(other.vitezaUnghiulara) {}

SenzorIMU& SenzorIMU::operator=(const SenzorIMU& other) {
    if (this != &other) {
        Senzor::operator=(other);
        acceleratieLongitudinala = other.acceleratieLongitudinala;
        vitezaUnghiulara = other.vitezaUnghiulara;
    }
    return *this;
}

SenzorIMU::~SenzorIMU() {
    std::cout << "[LOG] Destructor SenzorIMU apelat.\n";
}

void SenzorIMU::actualizeazaValoare(double valoareNoua) {
    valoareCurenta = valoareNoua;
}

void SenzorIMU::actualizeazaDateComplete(double vibratieRMS, double accelLong, double vitezaUnghi) {
    valoareCurenta = vibratieRMS;
    acceleratieLongitudinala = accelLong;
    vitezaUnghiulara = vitezaUnghi;
}

bool SenzorIMU::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    // Stare critica daca vibratiile depasesc pragul, se franeaza brusc (<= -0.55g)
    // sau se abordeaza un viraj agresiv (>= 45 grade/s)
    return (valoareCurenta >= pragCritic) ||
           (acceleratieLongitudinala <= -0.55) ||
           (vitezaUnghiulara >= 45.0);
}

std::string SenzorIMU::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Dinamica vehiculului si nivelul vibratiilor sunt in parametri normali.";
    }

    if (acceleratieLongitudinala <= -0.55) {
        return "ATENTIE VOCAL (IMU): Franare brusca detectata! Incearca sa anticipezi traficul si sa pastrezi o distanta de siguranta mai mare.";
    }

    if (vitezaUnghiulara >= 45.0) {
        return "ATENTIE VOCAL (IMU): Viraj abordat agresiv! Redu viteza inainte de abordarea virajelor.";
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << valoareCurenta;
    return "ATENTIE VOCAL (IMU): Vibratii neobisnuite detectate (" + oss.str() +
           " g). Verifica starea vehiculului si a drumului.";
}

double SenzorIMU::getAcceleratieLongitudinala() const {
    return acceleratieLongitudinala;
}

double SenzorIMU::getVitezaUnghiulara() const {
    return vitezaUnghiulara;
}