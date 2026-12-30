#ifndef WEATHER_API_H
#define WEATHER_API_H

#include "SenzorAQI.h"
#include "SenzorTemperatura.h"
#include "SenzorUV.h"
#include "SenzorUmiditate.h"
#include <istream>
#include <ostream>
#include <string>

class WeatherAPI {
public:
    enum class StareMeteo {
        NECUNOSCUT,
        SENIN,
        INNORAT,
        PLOAIE,
        FURTUNA,
        NINSOARE,
        CEATA
    };

    // Limite de validare si constante fizice / meteo
    static constexpr double PRESIUNE_STANDARD_HPA = 1013.25;
    static constexpr double PRESIUNE_MIN_HPA = 870.0;
    static constexpr double PRESIUNE_MAX_HPA = 1085.0;
    static constexpr double TEMP_MIN_C = -60.0;
    static constexpr double TEMP_MAX_C = 60.0;
    static constexpr double UV_MAX = 15.0;
    static constexpr double AQI_MAX = 500.0;
    static constexpr double PRAG_POLEI_C = 3.0;
    static constexpr double PRAG_AQI_EXTERIOR_POLUAT = 151.0; // aliniat cu scala Bosch IAQ
    static constexpr int MAX_VECHIME_CACHE_SEC = 1800;        // cache valid 30 min

private:
    std::string oras;
    double latitudine;
    double longitudine;
    double tempExterioaraC;
    double umiditateExterioara;
    double presiuneNivelMareHpa;
    double vitezaVantKmh;
    double indiceUVExtern;
    double aqiExterior;
    StareMeteo stareMeteo;
    int vechimeDateSecunde;
    bool esteOnline;
    bool areDateValide;
    std::string ultimaEroare;

public:
    // Constructori: default, de initializare si supraincarcat cu payload initial
    WeatherAPI();
    WeatherAPI(const std::string& oras_, double lat_, double lon_);
    WeatherAPI(const std::string& oras_,
               double lat_,
               double lon_,
               const std::string& payloadInitial);
    WeatherAPI(const WeatherAPI& other);
    WeatherAPI& operator=(const WeatherAPI& other);
    ~WeatherAPI();

    // Operator membru: avanseaza vechimea cache-ului meteo (ex. meteo += 120)
    WeatherAPI& operator+=(int secundeTrecute);

    void actualizeazaLocatie(double lat_, double lon_, const std::string& oras_ = "");
    bool actualizeazaDateMeteo(double tempExtC_,
                               double umidExt_,
                               double presiuneP0Hpa_,
                               double vantKmh_,
                               double uvExtern_,
                               double aqiExt_,
                               StareMeteo stare_,
                               int vechimeSec_ = 0);

    // Format fara dependente externe: "temp=12.5;hum=78;p0=1016.2;wind=18;uv=3.2;aqi=45;cond=PLOAIE"
    bool parseazaRaspunsSimplificat(const std::string& payload);

    void seteazaOffline(const std::string& motiv = "Conexiune meteo indisponibila.");
    void actualizeazaVechimeDate(int secunde);
    bool suntDateValideSiProaspete() const;

    // Presiune P0 pentru SenzorAQI (revine la 1013.25 hPa daca datele lipsesc sau au expirat)
    double getPresiuneReferintaHpa() const;

    // Fuziune cu senzorii din habitaclu
    double calculeazaDiferentaTemperatura(const SenzorTemperatura& senzorTemp) const;
    double calculeazaAltitudineCalibrata(const SenzorAQI& senzorAQI) const;
    bool esteRiscPolei() const;
    bool recomandaAerisire(const SenzorAQI& senzorAQI) const;
    std::string recomandaVentilatie(const SenzorAQI& senzorAQI) const;
    std::string valideazaUVCuExterior(const SenzorUV& senzorUV) const;
    std::string genereazaAvertizareMeteo(const SenzorTemperatura& senzorTemp,
                                        const SenzorUmiditate& senzorUmid,
                                        const SenzorAQI& senzorAQI) const;

    void afiseazaStare() const;

    const std::string& getOras() const;
    double getLatitudine() const;
    double getLongitudine() const;
    double getTempExterioaraC() const;
    double getUmiditateExterioara() const;
    double getPresiuneNivelMareHpa() const;
    double getVitezaVantKmh() const;
    double getIndiceUVExtern() const;
    double getAqiExterior() const;
    StareMeteo getStareMeteo() const;
    std::string getDescriereStareMeteo() const;
    int getVechimeDateSecunde() const;
    bool getEsteOnline() const;
    bool getAreDateValide() const;
    const std::string& getUltimaEroare() const;
};

// Operatori non-membri (nu necesita friend)
bool operator==(const WeatherAPI& lhs, const WeatherAPI& rhs);
std::ostream& operator<<(std::ostream& os, const WeatherAPI& api);
std::istream& operator>>(std::istream& is, WeatherAPI& api);

#endif