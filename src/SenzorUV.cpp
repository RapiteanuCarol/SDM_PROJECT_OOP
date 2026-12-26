#include "SenzorUV.h"

#include <cmath>
#include <iostream>

namespace {
uint8_t limiteazaRezolutie(uint8_t rez) {
    if (rez < SenzorUV::REZOLUTIE_MIN_BIT) {
        return SenzorUV::REZOLUTIE_MIN_BIT;
    }
    if (rez > SenzorUV::REZOLUTIE_MAX_BIT) {
        return SenzorUV::REZOLUTIE_MAX_BIT;
    }
    return rez;
}

double limiteazaFactorFereastra(double factor) {
    if (!std::isfinite(factor) || factor < 1.0) {
        return 1.0;
    }
    return factor;
}

const char* modCanalToString(SenzorUV::ModCanal mod) {
    return (mod == SenzorUV::ModCanal::UVS) ? "UVS (280-430 nm)" : "ALS (450-700 nm)";
}
} // namespace

SenzorUV::SenzorUV(int id_,
                   const std::string& nume_,
                   double pragUVI_,
                   int timpRaspunsMs_,
                   CastigUV castig_,
                   uint8_t rezolutieBiti_,
                   double factorFereastra_)
    : Senzor(id_,
             nume_,
             "UVI",
             (pragUVI_ < UVI_MIN) ? UVI_MIN : pragUVI_,
             (timpRaspunsMs_ < 1) ? TIMP_MASURA_18BIT_MS : timpRaspunsMs_),
      uvsRaw(0.0),
      uviAnterior(0.0),
      arePrimaCitire(false),
      modCanal(ModCanal::UVS),
      castig(castig_),
      rezolutieBiti(limiteazaRezolutie(rezolutieBiti_)),
      factorFereastra(limiteazaFactorFereastra(factorFereastra_)) {}

SenzorUV::SenzorUV(const SenzorUV& other)
    : Senzor(other),
      uvsRaw(other.uvsRaw),
      uviAnterior(other.uviAnterior),
      arePrimaCitire(other.arePrimaCitire),
      modCanal(other.modCanal),
      castig(other.castig),
      rezolutieBiti(other.rezolutieBiti),
      factorFereastra(other.factorFereastra) {}

SenzorUV& SenzorUV::operator=(const SenzorUV& other) {
    if (this != &other) {
        Senzor::operator=(other);
        uvsRaw = other.uvsRaw;
        uviAnterior = other.uviAnterior;
        arePrimaCitire = other.arePrimaCitire;
        modCanal = other.modCanal;
        castig = other.castig;
        rezolutieBiti = other.rezolutieBiti;
        factorFereastra = other.factorFereastra;
    }
    return *this;
}

SenzorUV::~SenzorUV() {
    std::cout << "[LOG] Destructor SenzorUV apelat.\n";
}

double SenzorUV::convertesteRawInUVI(uint32_t raw,
                                     CastigUV castigVal,
                                     uint8_t rezolutieVal,
                                     double wfac) {
    const uint8_t rezValid = limiteazaRezolutie(rezolutieVal);
    const double factorFereastraValid = limiteazaFactorFereastra(wfac);
    const double factorCastig = static_cast<double>(castigVal) / static_cast<double>(CastigUV::X18);
    const int diferentaBiti = static_cast<int>(rezValid) - static_cast<int>(REZOLUTIE_MAX_BIT);
    const double factorRezolutie = std::pow(2.0, diferentaBiti);

    const double sensibilitate = SENSIBILITATE_G18_20BIT * factorCastig * factorRezolutie;
    return (static_cast<double>(raw) / sensibilitate) * factorFereastraValid;
}

void SenzorUV::actualizeazaValoare(double valoareNoua) {
    if (!esteActiv || !std::isfinite(valoareNoua)) {
        return;
    }

    if (valoareNoua < UVI_MIN) {
        valoareNoua = UVI_MIN;
    }
    if (valoareNoua > UVI_MAX) {
        valoareNoua = UVI_MAX;
    }

    if (!arePrimaCitire) {
        uviAnterior = valoareNoua;
        valoareCurenta = valoareNoua;
        arePrimaCitire = true;
        return;
    }

    uviAnterior = valoareCurenta;
    valoareCurenta = valoareNoua;
}

void SenzorUV::actualizeazaDateUV(uint32_t rawCounts) {
    if (!esteActiv) {
        return;
    }

    uvsRaw = static_cast<double>(rawCounts);
    const double uviCalculat = convertesteRawInUVI(rawCounts, castig, rezolutieBiti, factorFereastra);
    actualizeazaValoare(uviCalculat);
}

bool SenzorUV::esteInStareCritica() const {
    if (!esteActiv || !arePrimaCitire) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string SenzorUV::getNivelRiscUV() const {
    if (valoareCurenta < 3.0) {
        return "Scazut";
    }
    if (valoareCurenta < 6.0) {
        return "Moderat";
    }
    if (valoareCurenta < 8.0) {
        return "Ridicat";
    }
    if (valoareCurenta < 11.0) {
        return "Foarte ridicat";
    }
    return "Extrem";
}

std::string SenzorUV::genereazaMesajVocal() const {
    if (!esteActiv) {
        return "Senzorul UV este inactiv.";
    }
    if (!esteInStareCritica()) {
        return "Nivelul radiatiei UV este " + getNivelRiscUV() + ".";
    }

    const int uviInt = static_cast<int>(std::round(valoareCurenta));
    return "ATENTIE VOCAL: Indice UV " + std::to_string(uviInt) +
           " (" + getNivelRiscUV() + "). Folositi parasolarul si ochelari de soare.";
}

void SenzorUV::afiseazaStare() const {
    Senzor::afiseazaStare();
    std::cout << "  [UV] Canal: " << modCanalToString(modCanal)
              << " | Risc: " << getNivelRiscUV()
              << " | Gain: " << static_cast<int>(castig) << "x"
              << " | Rezolutie: " << static_cast<int>(rezolutieBiti) << "-bit"
              << " | Raw: " << uvsRaw
              << " | wfac: " << factorFereastra << "\n";
}

double SenzorUV::calculeazaRaportUVPerKlux(const SenzorIluminat& senzorLum) const {
    const double lux = senzorLum.getValoareCurenta();
    if (lux < 100.0) {
        return 0.0; // evita impartirea la ~0 noaptea sau in tunel
    }
    return valoareCurenta / (lux / 1000.0);
}

std::string SenzorUV::analizeazaFuziuneSolara(const SenzorIluminat& senzorLum,
                                              const SenzorTemperatura& senzorTemp) const {
    if (!esteActiv || !senzorLum.getEsteActiv() || !senzorTemp.getEsteActiv()) {
        return "INFO (Fuziune Solara): Unul dintre senzorii necesari este inactiv.";
    }

    const double lux = senzorLum.getValoareCurenta();
    if (lux < PRAG_LUX_SOARE_PUTERNIC) {
        return "INFO (Fuziune Solara): Iluminare moderata sau scazuta; nu exista expunere solara intensa.";
    }

    const double raport = calculeazaRaportUVPerKlux(senzorLum);
    const bool tempRidicata = senzorTemp.esteInStareCritica() ||
                              (senzorTemp.getVariatieTemperatura() >= 1.0);

    // Caz 1: lumina puternica, dar UV mic raportat la lux (parbriz/geam inchis)
    if (raport < PRAG_RAPORT_UV_PER_KLUX_DESCHIS && !esteInStareCritica()) {
        if (tempRidicata) {
            return "ATENTIE VOCAL (Fuziune UV + Lux + Temp): Soare puternic cu geamurile inchise "
                   "(efect de sera detectat). Porniti climatizarea sau montati parasolarul.";
        }
        return "INFO (Fuziune UV + Lux): Lumina solara puternica filtrata de geamuri (UV redus in habitaclu).";
    }

    // Caz 2: lumina puternica + UV ridicat raportat la lux (geam deschis / expunere directa)
    if (esteInStareCritica() || raport >= PRAG_RAPORT_UV_PER_KLUX_DESCHIS) {
        return "ATENTIE VOCAL (Fuziune UV + Lux): Expunere UV directa ridicata (posibil geam deschis in soare). "
               "Folositi ochelari de soare sau parasolarul; risc UV " + getNivelRiscUV() + ".";
    }

    return "INFO (Fuziune Solara): Conditii solare normale pentru deplasare.";
}

void SenzorUV::setModCanal(ModCanal modNou) {
    modCanal = modNou;
}

void SenzorUV::setCastig(CastigUV castigNou) {
    castig = castigNou;
}

void SenzorUV::setRezolutieBiti(uint8_t rezNoua) {
    rezolutieBiti = limiteazaRezolutie(rezNoua);
}

void SenzorUV::setFactorFereastra(double factorNou) {
    factorFereastra = limiteazaFactorFereastra(factorNou);
}

SenzorUV::ModCanal SenzorUV::getModCanal() const { return modCanal; }
SenzorUV::CastigUV SenzorUV::getCastig() const { return castig; }
uint8_t SenzorUV::getRezolutieBiti() const { return rezolutieBiti; }
double SenzorUV::getFactorFereastra() const { return factorFereastra; }
double SenzorUV::getUvsRaw() const { return uvsRaw; }

double SenzorUV::getVariatieUVI() const {
    if (!arePrimaCitire) {
        return 0.0;
    }
    return valoareCurenta - uviAnterior;
}