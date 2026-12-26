#include "SenzorIluminat.h"

#include <cmath>
#include <iostream>

namespace {
uint8_t limiteazaMtreg(uint8_t val) {
    if (val < SenzorIluminat::MTREG_MIN) return SenzorIluminat::MTREG_MIN;
    if (val > SenzorIluminat::MTREG_MAX) return SenzorIluminat::MTREG_MAX;
    return val;
}
} // namespace

SenzorIluminat::SenzorIluminat(int id_,
                               const std::string& nume_,
                               double pragNoapteLux_,
                               double pragZiLux_,
                               int nrCitiriConfirmare_,
                               ModMasura mod_,
                               uint8_t mtreg_)
    : Senzor(id_,
             nume_,
             "lx",
             (pragNoapteLux_ < 0.0) ? 0.0 : pragNoapteLux_,
             (mod_ == ModMasura::L_RES) ? TIMP_L_RES_MS : TIMP_H_RES_MS),
      pragZiLux(pragZiLux_),
      mtreg(limiteazaMtreg(mtreg_)),
      modMasura(mod_),
      modNoapte(false),
      inSaturatie(false),
      contorConfirmare(0),
      nrCitiriConfirmare((nrCitiriConfirmare_ < 1) ? 1 : nrCitiriConfirmare_) {
    if (pragZiLux <= pragCritic) {
        pragZiLux = pragCritic + 100.0;
    }
}

SenzorIluminat::SenzorIluminat(const SenzorIluminat& other)
    : Senzor(other),
      pragZiLux(other.pragZiLux),
      mtreg(other.mtreg),
      modMasura(other.modMasura),
      modNoapte(other.modNoapte),
      inSaturatie(other.inSaturatie),
      contorConfirmare(other.contorConfirmare),
      nrCitiriConfirmare(other.nrCitiriConfirmare) {}

SenzorIluminat& SenzorIluminat::operator=(const SenzorIluminat& other) {
    if (this != &other) {
        Senzor::operator=(other);
        pragZiLux = other.pragZiLux;
        mtreg = other.mtreg;
        modMasura = other.modMasura;
        modNoapte = other.modNoapte;
        inSaturatie = other.inSaturatie;
        contorConfirmare = other.contorConfirmare;
        nrCitiriConfirmare = other.nrCitiriConfirmare;
    }
    return *this;
}

SenzorIluminat::~SenzorIluminat() = default;

double SenzorIluminat::convertesteRawInLux(uint16_t raw, uint8_t mtregVal, ModMasura mod) {
    const uint8_t mtregValid = limiteazaMtreg(mtregVal);
    double lux = (static_cast<double>(raw) / 1.2) *
                 (static_cast<double>(MTREG_DEFAULT) / static_cast<double>(mtregValid));
    if (mod == ModMasura::H_RES2) {
        lux /= 2.0;
    }
    return lux;
}

double SenzorIluminat::getLimitaSaturatieLux() const {
    const double maxTeoretic = convertesteRawInLux(65535, mtreg, modMasura);
    return (maxTeoretic < LUX_MAX_EXTINS) ? maxTeoretic : LUX_MAX_EXTINS;
}

void SenzorIluminat::actualizeazaValoare(double valoareNoua) {
    if (!esteActiv || !std::isfinite(valoareNoua)) {
        return;
    }

    if (valoareNoua < LUX_MIN) {
        valoareNoua = LUX_MIN;
    }

    const double limitaMax = getLimitaSaturatieLux();
    inSaturatie = (valoareNoua >= limitaMax * 0.99);
    valoareCurenta = (valoareNoua > limitaMax) ? limitaMax : valoareNoua;

    // Logica cu histerezis + debounce (nrCitiriConfirmare citiri consecutive)
    if (!modNoapte) {
        if (valoareCurenta < pragCritic) {
            ++contorConfirmare;
            if (contorConfirmare >= nrCitiriConfirmare) {
                modNoapte = true;
                contorConfirmare = 0;
            }
        } else {
            contorConfirmare = 0;
        }
    } else {
        if (valoareCurenta > pragZiLux) {
            ++contorConfirmare;
            if (contorConfirmare >= nrCitiriConfirmare) {
                modNoapte = false;
                contorConfirmare = 0;
            }
        } else {
            contorConfirmare = 0;
        }
    }
}

bool SenzorIluminat::esteInStareCritica() const {
    return esteActiv && modNoapte;
}

std::string SenzorIluminat::genereazaMesajVocal() const {
    if (!esteActiv) {
        return "Senzorul de iluminat este inactiv.";
    }
    if (modNoapte) {
        return "Atentie! Luminozitate scazuta. Verificati aprinderea farurilor; UI trece in modul de noapte.";
    }
    if (inSaturatie) {
        return "Luminozitate solara foarte intensa. Se recomanda utilizarea parasolarului.";
    }
    return "Nivelul de iluminat este optim pentru deplasare.";
}

void SenzorIluminat::afiseazaStare() const {
    Senzor::afiseazaStare();
    std::cout << "  [Iluminat] Mod: " << (modNoapte ? "NOAPTE/TUNEL" : "ZI")
              << " | Praguri: <" << pragCritic << " / >" << pragZiLux << " lx"
              << " | MTreg: " << static_cast<int>(mtreg)
              << " | Saturatie: " << (inSaturatie ? "DA" : "NU")
              << " | Luminozitate UI: " << getLuminozitateRecomandataUI() << "%\n";
}

void SenzorIluminat::setMtreg(uint8_t mtregNou) {
    mtreg = limiteazaMtreg(mtregNou);
}

void SenzorIluminat::setModMasura(ModMasura modNou) {
    modMasura = modNou;
    timpRaspunsMs = (modMasura == ModMasura::L_RES) ? TIMP_L_RES_MS : TIMP_H_RES_MS;
}

uint8_t SenzorIluminat::getMtreg() const {
    return mtreg;
}

SenzorIluminat::ModMasura SenzorIluminat::getModMasura() const {
    return modMasura;
}

double SenzorIluminat::getPragZiLux() const {
    return pragZiLux;
}

bool SenzorIluminat::esteModNoapte() const {
    return modNoapte;
}

bool SenzorIluminat::esteInSaturatie() const {
    return inSaturatie;
}

int SenzorIluminat::getLuminozitateRecomandataUI() const {
    if (modNoapte || valoareCurenta < 50.0) {
        return 20;
    }
    if (valoareCurenta < 300.0) {
        return 45;
    }
    if (valoareCurenta < 2000.0) {
        return 70;
    }
    return 100;
}