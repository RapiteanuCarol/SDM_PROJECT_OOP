#ifndef SENZOR_IMU_H
#define SENZOR_IMU_H

#include "Senzor.h"

class SenzorIMU : public Senzor {
private:
    double acceleratieLongitudinala; // in g (negativ = franare, pozitiv = accelerare)
    double vitezaUnghiulara;         // in grade/secunda (giroscop - ruliu/viraje)

public:
    // Timp de raspuns implicit: 20 ms (esantionare rapida la 50 Hz)
    SenzorIMU(int id_, const std::string& nume_, double pragCriticVibratii_, int timpRaspunsMs_ = 20);
    SenzorIMU(const SenzorIMU& other);
    SenzorIMU& operator=(const SenzorIMU& other);
    ~SenzorIMU() override;

    void actualizeazaValoare(double valoareNoua) override;
    void actualizeazaDateComplete(double vibratieRMS, double accelLong, double vitezaUnghi);

    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    double getAcceleratieLongitudinala() const;
    double getVitezaUnghiulara() const;
};

#endif