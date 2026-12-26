#include "SenzorAQI.h"

#include <cmath>
#include <iostream>

SenzorAQI::SenzorAQI(int id_,
                     const std::string& nume_,
                     double pragIAQ_,
                     int timpRaspunsMs_)
    : Senzor(id_,
             nume_,
             "IAQ",
             (pragIAQ_ < IAQ_MIN) ? IAQ_MIN : ((pragIAQ_ > IAQ_MAX) ? IAQ_MAX : pragIAQ_),
             (timpRaspunsMs_ < 1) ? TIMP_BSEC_LP_MS : timpRaspunsMs_),
      iaqAnterior(0.0),
      arePrimaCitire(false),
      acurateteIAQ(0),
      areDateBSEC(false),
      presiuneHpa(PRESIUNE_STANDARD_HPA),
      presiuneAnterioaraHpa(PRESIUNE_STANDARD_HPA),
      arePrimaPresiune(false),
      rezistentaGazOhm(0.0),
      eCO2Ppm(0.0),
      bVocPpm(0.0) {}

SenzorAQI::SenzorAQI(const SenzorAQI& other)
    : Senzor(other),
      iaqAnterior(other.iaqAnterior),
      arePrimaCitire(other.arePrimaCitire),
      acurateteIAQ(other.acurateteIAQ),
      areDateBSEC(other.areDateBSEC),
      presiuneHpa(other.presiuneHpa),
      presiuneAnterioaraHpa(other.presiuneAnterioaraHpa),
      arePrimaPresiune(other.arePrimaPresiune),
      rezistentaGazOhm(other.rezistentaGazOhm),
      eCO2Ppm(other.eCO2Ppm),
      bVocPpm(other.bVocPpm) {}

SenzorAQI& SenzorAQI::operator=(const SenzorAQI& other) {
    if (this != &other) {
        Senzor::operator=(other);
        iaqAnterior = other.iaqAnterior;
        arePrimaCitire = other.arePrimaCitire;
        acurateteIAQ = other.acurateteIAQ;
        areDateBSEC = other.areDateBSEC;
        presiuneHpa = other.presiuneHpa;
        presiuneAnterioaraHpa = other.presiuneAnterioaraHpa;
        arePrimaPresiune = other.arePrimaPresiune;
        rezistentaGazOhm = other.rezistentaGazOhm;
        eCO2Ppm = other.eCO2Ppm;
        bVocPpm = other.bVocPpm;
    }
    return *this;
}

SenzorAQI::~SenzorAQI() {
    std::cout << "[LOG] Destructor SenzorAQI apelat.\n";
}

void SenzorAQI::actualizeazaValoare(double valoareNoua) {
    if (!esteActiv || !std::isfinite(valoareNoua)) {
        return;
    }

    if (valoareNoua < IAQ_MIN) {
        valoareNoua = IAQ_MIN;
    }
    if (valoareNoua > IAQ_MAX) {
        valoareNoua = IAQ_MAX;
    }

    if (!arePrimaCitire) {
        iaqAnterior = valoareNoua;
        valoareCurenta = valoareNoua;
        arePrimaCitire = true;
        return;
    }

    iaqAnterior = valoareCurenta;
    valoareCurenta = valoareNoua;
}

void SenzorAQI::actualizeazaDateComplete(double iaq,
                                         uint8_t acuratete,
                                         double presiuneNouaHpa,
                                         double rezGazOhm,
                                         double eCO2EstimPpm,
                                         double bVocEstimPpm) {
    if (!esteActiv) {
        return;
    }

    actualizeazaValoare(iaq);
    acurateteIAQ = (acuratete > 3) ? 3 : acuratete;
    areDateBSEC = true;

    if (std::isfinite(presiuneNouaHpa) &&
        presiuneNouaHpa >= PRESIUNE_MIN_HPA &&
        presiuneNouaHpa <= PRESIUNE_MAX_HPA) {
        if (!arePrimaPresiune) {
            presiuneAnterioaraHpa = presiuneNouaHpa;
            presiuneHpa = presiuneNouaHpa;
            arePrimaPresiune = true;
        } else {
            presiuneAnterioaraHpa = presiuneHpa;
            presiuneHpa = presiuneNouaHpa;
        }
    }

    if (std::isfinite(rezGazOhm) && rezGazOhm >= 0.0) {
        rezistentaGazOhm = rezGazOhm;
    }
    if (std::isfinite(eCO2EstimPpm) && eCO2EstimPpm >= 0.0) {
        eCO2Ppm = eCO2EstimPpm;
    }
    if (std::isfinite(bVocEstimPpm) && bVocEstimPpm >= 0.0) {
        bVocPpm = bVocEstimPpm;
    }
}

bool SenzorAQI::esteInStareCritica() const {
    if (!esteActiv || !arePrimaCitire) {
        return false;
    }
    // Evita alarmele false cat timp BSEC este inca in faza de stabilizare (accuracy 0)
    if (areDateBSEC && acurateteIAQ == 0) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorAQI::getCategorieIAQ() const {
    const int iaqInt = static_cast<int>(std::round(valoareCurenta));
    if (iaqInt <= 50) {
        return "Excelent";
    }
    if (iaqInt <= 100) {
        return "Bun";
    }
    if (iaqInt <= 150) {
        return "Usor poluat";
    }
    if (iaqInt <= 200) {
        return "Moderat poluat";
    }
    if (iaqInt <= 250) {
        return "Puternic poluat";
    }
    if (iaqInt <= 350) {
        return "Sever poluat";
    }
    return "Extrem poluat";
}

std::string SenzorAQI::getDescriereAcuratete() const {
    switch (acurateteIAQ) {
        case 0: return "Stabilizare (necalibrat)";
        case 1: return "Precizie scazuta";
        case 2: return "In calibrare";
        case 3: return "Calibrat complet";
        default: return "Necunoscut";
    }
}

bool SenzorAQI::esteCalibratBSEC() const {
    return areDateBSEC && acurateteIAQ >= 2;
}

std::string SenzorAQI::genereazaMesajVocal() const {
    if (!esteActiv) {
        return "Senzorul de calitate a aerului este inactiv.";
    }
    if (areDateBSEC && acurateteIAQ == 0) {
        return "Senzorul de calitate a aerului este inca in faza de stabilizare si calibrare.";
    }
    if (!esteInStareCritica()) {
        return "Calitatea aerului din habitaclu este: " + getCategorieIAQ() + ".";
    }

    const int iaqInt = static_cast<int>(std::round(valoareCurenta));
    if (iaqInt >= 251) {
        return "ATENTIE VOCAL: Aer " + getCategorieIAQ() + " (IAQ " + std::to_string(iaqInt) +
               "). Activati recircularea sau aerisiti habitaclul imediat daca aerul exterior este curat.";
    }
    return "ATENTIE VOCAL: Calitate slaba a aerului (" + getCategorieIAQ() +
           ", IAQ " + std::to_string(iaqInt) + "). Verificati ventilatia habitaclului.";
}

void SenzorAQI::afiseazaStare() const {
    Senzor::afiseazaStare();
    std::cout << "  [AQI] Categorie: " << getCategorieIAQ()
              << " | Acuratete BSEC: " << static_cast<int>(acurateteIAQ)
              << "/3 (" << getDescriereAcuratete() << ")"
              << " | Presiune: " << presiuneHpa << " hPa"
              << " | R_gaz: " << rezistentaGazOhm << " Ohm"
              << " | eCO2 (estimat): " << eCO2Ppm << " ppm\n";
}

double SenzorAQI::calculeazaAltitudineEstimata(double presiuneNivelMareHpa) const {
    if (!arePrimaPresiune || !std::isfinite(presiuneNivelMareHpa) || presiuneNivelMareHpa <= 0.0) {
        return 0.0;
    }
    return 44330.0 * (1.0 - std::pow(presiuneHpa / presiuneNivelMareHpa, 0.1903));
}

double SenzorAQI::getVariatieIAQ() const {
    if (!arePrimaCitire) {
        return 0.0;
    }
    return valoareCurenta - iaqAnterior;
}

double SenzorAQI::getVariatiePresiuneHpa() const {
    if (!arePrimaPresiune) {
        return 0.0;
    }
    return presiuneHpa - presiuneAnterioaraHpa;
}

bool SenzorAQI::esteScadereBruscaPresiune(double pragScadereHpa) const {
    if (!arePrimaPresiune || !std::isfinite(pragScadereHpa)) {
        return false;
    }
    return getVariatiePresiuneHpa() <= -std::fabs(pragScadereHpa);
}

uint8_t SenzorAQI::getAcurateteIAQ() const { return acurateteIAQ; }
double SenzorAQI::getPresiuneHpa() const { return presiuneHpa; }
double SenzorAQI::getRezistentaGazOhm() const { return rezistentaGazOhm; }
double SenzorAQI::getECO2Ppm() const { return eCO2Ppm; }
double SenzorAQI::getBVocPpm() const { return bVocPpm; }