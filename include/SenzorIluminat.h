#ifndef SENZOR_ILUMINAT_H
#define SENZOR_ILUMINAT_H

#include "Senzor.h"
#include <cstdint>
#include <string>

class SenzorIluminat : public Senzor {
public:
    enum class ModMasura {
        L_RES,   // rezolutie 4 lx, max 24 ms
        H_RES,   // rezolutie 1 lx, max 180 ms (filtru 50/60 Hz)
        H_RES2   // rezolutie 0.5 lx, max 180 ms (filtru 50/60 Hz)
    };

    // Specificatii din datasheet ROHM BH1750FVI (modul GY-302)
    static constexpr uint8_t ADRESA_I2C_DEFAULT = 0x23; // ADDR la GND / liber
    static constexpr uint8_t ADRESA_I2C_ALT = 0x5C;     // ADDR la 3.3V
    static constexpr uint8_t MTREG_MIN = 31;
    static constexpr uint8_t MTREG_DEFAULT = 69;
    static constexpr uint8_t MTREG_MAX = 254;
    static constexpr double LUX_MIN = 0.0;
    static constexpr double LUX_MAX_DEFAULT = 54612.5;  // H-Res la MTreg = 69
    static constexpr double LUX_MAX_EXTINS = 100000.0;  // limita practica la MTreg = 31
    static constexpr int TIMP_L_RES_MS = 24;
    static constexpr int TIMP_H_RES_MS = 180;

private:
    double pragZiLux;          // pragul de iesire din modul noapte/tunel (histerezis)
    uint8_t mtreg;             // registru sensibilitate/timp integrare (31..254)
    ModMasura modMasura;
    bool modNoapte;
    bool inSaturatie;
    int contorConfirmare;
    int nrCitiriConfirmare;    // filtru debounce impotriva umbrelor scurte

public:
    // pragCritic din clasa de baza reprezinta pragul de intrare in modul noapte/tunel (pragNoapteLux_)
    SenzorIluminat(int id_,
                   const std::string& nume_,
                   double pragNoapteLux_ = 80.0,
                   double pragZiLux_ = 300.0,
                   int nrCitiriConfirmare_ = 3,
                   ModMasura mod_ = ModMasura::H_RES,
                   uint8_t mtreg_ = MTREG_DEFAULT);
    SenzorIluminat(const SenzorIluminat& other);
    SenzorIluminat& operator=(const SenzorIluminat& other);
    ~SenzorIluminat() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;
    void afiseazaStare() const override;

    // Conversie directa din valoarea bruta pe 16 biti (pentru integrarea ulterioara cu ESP32)
    static double convertesteRawInLux(uint16_t raw,
                                      uint8_t mtregVal = MTREG_DEFAULT,
                                      ModMasura mod = ModMasura::H_RES);

    double getLimitaSaturatieLux() const;
    void setMtreg(uint8_t mtregNou);
    void setModMasura(ModMasura modNou);

    uint8_t getMtreg() const;
    ModMasura getModMasura() const;
    double getPragZiLux() const;
    bool esteModNoapte() const;
    bool esteInSaturatie() const;

    // Procent recomandat (0..100%) pentru luminozitatea automata a ecranului UI
    int getLuminozitateRecomandataUI() const;
};

#endif