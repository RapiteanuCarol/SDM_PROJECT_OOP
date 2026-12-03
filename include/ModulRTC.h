#ifndef MODUL_RTC_H
#define MODUL_RTC_H

#include "Senzor.h"
#include "SenzorIMU.h"

class ModulRTC : public Senzor {
private:
    std::string dataCurenta;
    std::string oraCurenta;
    double vibratieReferintaInitiala;

public:
    // Timp de raspuns implicit: 1000 ms (actualizare ceas la 1 Hz pe I2C)
    // valoareCurenta = zile trecute de la ultima revizie; pragCritic = 365 zile
    ModulRTC(int id_, const std::string& nume_, double pragZileRevizie_ = 365.0,
             double vibratieReferinta_ = 0.08, int timpRaspunsMs_ = 1000);
    ModulRTC(const ModulRTC& other);
    ModulRTC& operator=(const ModulRTC& other);
    ~ModulRTC() override;

    void actualizeazaValoare(double valoareNoua) override;
    void actualizeazaTimpSiUzura(const std::string& dataNoua, const std::string& oraNoua, double zileDeLaRevizie);

    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;

    std::string getDataCurenta() const;
    std::string getOraCurenta() const;
    std::string genereazaTimestamp() const;
    double getVibratieReferintaInitiala() const;

    // Fuziune temporala: RTC (timp scurs) + IMU (vibratii curente vs. referinta initiala) -> Uzura progresiva
    std::string analizeazaImbatranireComponente(const SenzorIMU& imu) const;
};

#endif