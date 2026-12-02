#include "SenzorPresiuneSonora.h"

SenzorPresiuneSonora::SenzorPresiuneSonora(int id_, const std::string& nume_, double pragCriticDb_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "dB", pragCriticDb_, timpRaspunsMs_),
      frecventaDominantaHz(0.0) {}

SenzorPresiuneSonora::SenzorPresiuneSonora(const SenzorPresiuneSonora& other)
    : Senzor(other),
      frecventaDominantaHz(other.frecventaDominantaHz) {}

SenzorPresiuneSonora& SenzorPresiuneSonora::operator=(const SenzorPresiuneSonora& other) {
    if (this != &other) {
        Senzor::operator=(other);
        frecventaDominantaHz = other.frecventaDominantaHz;
    }
    return *this;
}

SenzorPresiuneSonora::~SenzorPresiuneSonora() {
    std::cout << "[LOG] Destructor SenzorPresiuneSonora apelat.\n";
}

void SenzorPresiuneSonora::actualizeazaValoare(double valoareNoua) {
    valoareCurenta = valoareNoua;
}

void SenzorPresiuneSonora::actualizeazaSpectruFFT(double nivelDb, double frecventaHz) {
    valoareCurenta = nivelDb;
    frecventaDominantaHz = frecventaHz;
}

bool SenzorPresiuneSonora::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorPresiuneSonora::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Nivelul acustic din habitaclu este in parametri normali.";
    }

    return "ATENTIE VOCAL (Acustic): Nivel sonor ridicat (" +
           std::to_string(static_cast<int>(valoareCurenta)) +
           " dB) la frecventa dominanta de " +
           std::to_string(static_cast<int>(frecventaDominantaHz)) + " Hz.";
}

double SenzorPresiuneSonora::getFrecventaDominantaHz() const {
    return frecventaDominantaHz;
}

std::string SenzorPresiuneSonora::analizeazaFuziuneVibroAcustica(const SenzorIMU& imu) const {
    const bool zgomotCritic = esteInStareCritica();
    const bool dinamicaCritica = imu.esteInStareCritica();

    if (zgomotCritic && dinamicaCritica) {
        const int freqInt = static_cast<int>(frecventaDominantaHz);
        if (frecventaDominantaHz >= 1000.0) {
            return "ATENTIE VOCAL (Fuziune IMU + FFT): Vibratii ridicate insotite de zgomot acut (" +
                   std::to_string(freqInt) +
                   " Hz). Posibila uzura la rulmenti sau sistemul de franare!";
        }
        return "ATENTIE VOCAL (Fuziune IMU + FFT): Soc mecanic si vibratii puternice detectate (" +
               std::to_string(freqInt) +
               " Hz). Verifica starea drumului, suspensia si echilibrarea rotilor.";
    }

    if (zgomotCritic && !dinamicaCritica) {
        return "INFO (Fuziune IMU + FFT): Nivel sonor ridicat in habitaclu (" +
               std::to_string(static_cast<int>(valoareCurenta)) +
               " dB), fara vibratii mecanice asociate (zgomot ambiental / muzica).";
    }

    if (!zgomotCritic && dinamicaCritica) {
        return imu.genereazaMesajVocal();
    }

    return "Parametrii dinamici si acustici ai vehiculului sunt optimi.";
}