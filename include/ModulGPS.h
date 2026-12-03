#ifndef MODUL_GPS_H
#define MODUL_GPS_H

#include "Senzor.h"
#include "SenzorIMU.h"

class ModulGPS : public Senzor {
private:
    double latitudine;
    double longitudine;
    double vitezaAnterioara;
    double pragVitezaCroaziera;

public:
    ModulGPS(int id_, const std::string& nume_, double pragVitezaExcesivaKmh_,
             double pragVitezaCroazieraKmh_ = 50.0, int timpRaspunsMs_ = 1000);
    ModulGPS(const ModulGPS& other);
    ModulGPS& operator=(const ModulGPS& other);
    ~ModulGPS() override;

    void actualizeazaValoare(double valoareNoua) override;
    void actualizeazaDateGPS(double vitezaKmh, double lat, double lon);

    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    double getLatitudine() const;
    double getLongitudine() const;
    double getVariatieViteza() const;
    double getPragVitezaCroaziera() const;

    std::string analizeazaFuziuneDinamica(const SenzorIMU& imu) const;
};

#endif