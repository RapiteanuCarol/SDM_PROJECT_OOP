#ifndef SENZOR_AQI_H
#define SENZOR_AQI_H

#include "Senzor.h"
#include <cstdint>
#include <string>

class SenzorAQI : public Senzor {
public:
    // Specificatii Pimoroni BME680 / Bosch BSEC (modul Low Power: 1 masura / 3 s)
    static constexpr uint8_t ADRESA_I2C_DEFAULT = 0x76; // Pimoroni BME680
    static constexpr uint8_t ADRESA_I2C_ALT = 0x77;     // CJMCU-680 / SDO la 3.3V
    static constexpr double IAQ_MIN = 0.0;
    static constexpr double IAQ_MAX = 500.0;
    static constexpr double PRESIUNE_MIN_HPA = 300.0;
    static constexpr double PRESIUNE_MAX_HPA = 1100.0;
    static constexpr double PRESIUNE_STANDARD_HPA = 1013.25;
    static constexpr int TIMP_BSEC_LP_MS = 3000;

private:
    double iaqAnterior;
    bool arePrimaCitire;
    uint8_t acurateteIAQ;         // 0 = stabilizare, 1 = mica, 2 = medie, 3 = calibrat
    bool areDateBSEC;             // devine true cand datele vin complet prin actualizeazaDateComplete
    double presiuneHpa;
    double presiuneAnterioaraHpa;
    bool arePrimaPresiune;
    double rezistentaGazOhm;      // rezistenta senzorului MOX (raw)
    double eCO2Ppm;               // CO2 echivalent estimat din VOC (NU masurare NDIR directa)
    double bVocPpm;               // breath-VOC echivalent estimat

public:
    // pragCritic din Senzor este valoarea IAQ de alerta (151.0 = inceputul zonei "Moderat poluat")
    SenzorAQI(int id_,
              const std::string& nume_,
              double pragIAQ_ = 151.0,
              int timpRaspunsMs_ = TIMP_BSEC_LP_MS);
    SenzorAQI(const SenzorAQI& other);
    SenzorAQI& operator=(const SenzorAQI& other);
    ~SenzorAQI() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;
    void afiseazaStare() const override;

    // Actualizare completa cand datele vin din BSEC / driverul BME680
    void actualizeazaDateComplete(double iaq,
                                  uint8_t acuratete,
                                  double presiuneNouaHpa,
                                  double rezGazOhm = 0.0,
                                  double eCO2EstimPpm = 0.0,
                                  double bVocEstimPpm = 0.0);

    std::string getCategorieIAQ() const;
    std::string getDescriereAcuratete() const;
    bool esteCalibratBSEC() const;

    // Formula barometrica (p0 poate fi furnizat ulterior din WeatherAPI)
    double calculeazaAltitudineEstimata(double presiuneNivelMareHpa = PRESIUNE_STANDARD_HPA) const;
    double getVariatieIAQ() const;
    double getVariatiePresiuneHpa() const;
    bool esteScadereBruscaPresiune(double pragScadereHpa = 1.5) const;

    uint8_t getAcurateteIAQ() const;
    double getPresiuneHpa() const;
    double getRezistentaGazOhm() const;
    double getECO2Ppm() const;
    double getBVocPpm() const;
};

#endif