#ifndef SENZOR_PRESIUNE_SONORA_H
#define SENZOR_PRESIUNE_SONORA_H

#include "Senzor.h"
#include "SenzorIMU.h"

class SenzorPresiuneSonora : public Senzor {
private:
    double frecventaDominantaHz; // Frecventa principala extrasa prin FFT pe ESP32

public:
    // Timp de raspuns implicit: 20 ms (achizitie rapida pentru analiza spectrala)
    SenzorPresiuneSonora(int id_, const std::string& nume_, double pragCriticDb_, int timpRaspunsMs_ = 20);
    SenzorPresiuneSonora(const SenzorPresiuneSonora& other);
    SenzorPresiuneSonora& operator=(const SenzorPresiuneSonora& other);
    ~SenzorPresiuneSonora() override;

    void actualizeazaValoare(double valoareNoua) override;
    void actualizeazaSpectruFFT(double nivelDb, double frecventaHz);

    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    double getFrecventaDominantaHz() const;

    // Fuziune intre 2 senzori: Presiune Sonora (FFT) + IMU -> Diagnostic mecanic vs. zgomot ambiental
    std::string analizeazaFuziuneVibroAcustica(const SenzorIMU& imu) const;
};

#endif