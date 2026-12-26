#ifndef SENZOR_UV_H
#define SENZOR_UV_H

#include "Senzor.h"
#include "SenzorIluminat.h"
#include "SenzorTemperatura.h"
#include <cstdint>
#include <string>

class SenzorUV : public Senzor {
public:
    // Canalul activ al modulului DFRobot SEN0540 (cipul citeste cate unul pe rand)
    enum class ModCanal {
        UVS,   // canal unic UV combinat (280-430 nm: UVA + UVB)
        ALS    // canal lumina ambientala (450-700 nm, rezerva pentru BH1750)
    };

    // Castigurile interne (Gain) ale cipului Lite-On LTR-390UV-01
    enum class CastigUV {
        X1  = 1,
        X3  = 3,
        X6  = 6,
        X9  = 9,
        X18 = 18
    };

    // Specificatii hardware DFRobot SEN0540 V1.0 / LTR-390UV-01
    static constexpr uint8_t ADRESA_I2C_DEFAULT = 0x1C;       // NU 0x53 (adresa cipului gol)
    static constexpr double UVI_MIN = 0.0;
    static constexpr double UVI_MAX = 15.0;                   // plafon de validare software
    static constexpr double SENSIBILITATE_G18_20BIT = 2300.0; // counts / UVI la Gain 18x, 20-bit
    static constexpr uint8_t REZOLUTIE_MIN_BIT = 13;
    static constexpr uint8_t REZOLUTIE_DEFAULT_BIT = 18;      // timp de integrare ~100 ms
    static constexpr uint8_t REZOLUTIE_MAX_BIT = 20;          // timp de integrare ~400 ms
    static constexpr int TIMP_MASURA_18BIT_MS = 100;
    static constexpr double PRAG_LUX_SOARE_PUTERNIC = 5000.0;
    static constexpr double PRAG_RAPORT_UV_PER_KLUX_DESCHIS = 0.06; // orientativ, de calibrat pe masina

private:
    double uvsRaw;              // ultima citire bruta (counts) de pe canalul UVS
    double uviAnterior;         // folosit pentru variatia intre doua citiri consecutive
    bool arePrimaCitire;        // evita variatie falsa fata de 0.0 la prima citire
    ModCanal modCanal;
    CastigUV castig;
    uint8_t rezolutieBiti;      // 13..20 biti
    double factorFereastra;     // compensare atenuare geam / carcasa (>= 1.0)

public:
    // pragCritic din Senzor este Indicele UV de alarma (6.0 = risc Ridicat)
    SenzorUV(int id_,
             const std::string& nume_,
             double pragUVI_ = 6.0,
             int timpRaspunsMs_ = TIMP_MASURA_18BIT_MS,
             CastigUV castig_ = CastigUV::X18,
             uint8_t rezolutieBiti_ = REZOLUTIE_DEFAULT_BIT,
             double factorFereastra_ = 1.0);
    SenzorUV(const SenzorUV& other);
    SenzorUV& operator=(const SenzorUV& other);
    ~SenzorUV() override;

    void actualizeazaValoare(double valoareNoua) override;
    bool esteInStareCritica() const override;
    std::string genereazaMesajVocal() const override;
    void afiseazaStare() const override;

    // Conversie statica din counts brute in Indice UV (UVI)
    static double convertesteRawInUVI(uint32_t raw,
                                      CastigUV castigVal = CastigUV::X18,
                                      uint8_t rezolutieVal = REZOLUTIE_DEFAULT_BIT,
                                      double wfac = 1.0);

    // Actualizare cand pe ESP32 am direct numarul brut (counts)
    void actualizeazaDateUV(uint32_t rawCounts);

    // Clasificare OMS dupa Indicele UV (Scazut .. Extrem)
    std::string getNivelRiscUV() const;

    // Fuziune cu Iluminat (raport UVI per 1000 lx) si Temperatura (efect de sera)
    double calculeazaRaportUVPerKlux(const SenzorIluminat& senzorLum) const;
    std::string analizeazaFuziuneSolara(const SenzorIluminat& senzorLum,
                                       const SenzorTemperatura& senzorTemp) const;

    void setModCanal(ModCanal modNou);
    void setCastig(CastigUV castigNou);
    void setRezolutieBiti(uint8_t rezNoua);
    void setFactorFereastra(double factorNou);

    ModCanal getModCanal() const;
    CastigUV getCastig() const;
    uint8_t getRezolutieBiti() const;
    double getFactorFereastra() const;
    double getUvsRaw() const;
    double getVariatieUVI() const;
};

#endif