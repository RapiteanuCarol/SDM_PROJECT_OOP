#include "WeatherAPI.h"
#include "ExceptiiSistem.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
constexpr double EPS_EGALITATE = 1e-6;

std::string trimText(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() &&
           std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string toUpperText(const std::string& text) {
    std::string rezultat = text;
    for (std::size_t i = 0; i < rezultat.size(); ++i) {
        rezultat[i] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(rezultat[i])));
    }
    return rezultat;
}

bool incearcaParseDouble(const std::string& val, double& out) {
    if (val.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    const double parsed = std::strtod(val.c_str(), &endPtr);
    if (endPtr == val.c_str() || *endPtr != '\0' || !std::isfinite(parsed)) {
        return false;
    }
    out = parsed;
    return true;
}

const char* stareMeteoToString(WeatherAPI::StareMeteo stare) {
    switch (stare) {
        case WeatherAPI::StareMeteo::SENIN:      return "Senin";
        case WeatherAPI::StareMeteo::INNORAT:    return "Innorat";
        case WeatherAPI::StareMeteo::PLOAIE:     return "Ploaie";
        case WeatherAPI::StareMeteo::FURTUNA:    return "Furtuna";
        case WeatherAPI::StareMeteo::NINSOARE:   return "Ninsoare";
        case WeatherAPI::StareMeteo::CEATA:      return "Ceata";
        case WeatherAPI::StareMeteo::NECUNOSCUT:
        default:                                 return "Necunoscut";
    }
}

WeatherAPI::StareMeteo stringToStareMeteo(const std::string& text) {
    const std::string sus = toUpperText(trimText(text));
    if (sus == "SENIN" || sus == "CLEAR")        return WeatherAPI::StareMeteo::SENIN;
    if (sus == "INNORAT" || sus == "CLOUDS")     return WeatherAPI::StareMeteo::INNORAT;
    if (sus == "PLOAIE" || sus == "RAIN")        return WeatherAPI::StareMeteo::PLOAIE;
    if (sus == "FURTUNA" || sus == "STORM")      return WeatherAPI::StareMeteo::FURTUNA;
    if (sus == "NINSOARE" || sus == "SNOW")      return WeatherAPI::StareMeteo::NINSOARE;
    if (sus == "CEATA" || sus == "FOG")          return WeatherAPI::StareMeteo::CEATA;
    return WeatherAPI::StareMeteo::NECUNOSCUT;
}

bool aproapeEgale(double a, double b) {
    return std::fabs(a - b) < EPS_EGALITATE;
}
} // namespace

WeatherAPI::WeatherAPI()
    : WeatherAPI("Bucuresti", 44.4268, 26.1025) {}

WeatherAPI::WeatherAPI(const std::string& oras_, double lat_, double lon_)
    : oras(oras_.empty() ? "Necunoscut" : oras_),
      latitudine(lat_),
      longitudine(lon_),
      tempExterioaraC(0.0),
      umiditateExterioara(0.0),
      presiuneNivelMareHpa(PRESIUNE_STANDARD_HPA),
      vitezaVantKmh(0.0),
      indiceUVExtern(0.0),
      aqiExterior(0.0),
      stareMeteo(StareMeteo::NECUNOSCUT),
      vechimeDateSecunde(0),
      esteOnline(false),
      areDateValide(false),
      ultimaEroare("") {}

WeatherAPI::WeatherAPI(const std::string& oras_,
                       double lat_,
                       double lon_,
                       const std::string& payloadInitial)
    : WeatherAPI(oras_, lat_, lon_) {
    if (!parseazaRaspunsSimplificat(payloadInitial)) {
        throw EroareValidareDate(ultimaEroare, "WeatherAPI", 111);
    }
}

WeatherAPI::WeatherAPI(const WeatherAPI& other)
    : oras(other.oras),
      latitudine(other.latitudine),
      longitudine(other.longitudine),
      tempExterioaraC(other.tempExterioaraC),
      umiditateExterioara(other.umiditateExterioara),
      presiuneNivelMareHpa(other.presiuneNivelMareHpa),
      vitezaVantKmh(other.vitezaVantKmh),
      indiceUVExtern(other.indiceUVExtern),
      aqiExterior(other.aqiExterior),
      stareMeteo(other.stareMeteo),
      vechimeDateSecunde(other.vechimeDateSecunde),
      esteOnline(other.esteOnline),
      areDateValide(other.areDateValide),
      ultimaEroare(other.ultimaEroare) {}

WeatherAPI& WeatherAPI::operator=(const WeatherAPI& other) {
    if (this != &other) {
        oras = other.oras;
        latitudine = other.latitudine;
        longitudine = other.longitudine;
        tempExterioaraC = other.tempExterioaraC;
        umiditateExterioara = other.umiditateExterioara;
        presiuneNivelMareHpa = other.presiuneNivelMareHpa;
        vitezaVantKmh = other.vitezaVantKmh;
        indiceUVExtern = other.indiceUVExtern;
        aqiExterior = other.aqiExterior;
        stareMeteo = other.stareMeteo;
        vechimeDateSecunde = other.vechimeDateSecunde;
        esteOnline = other.esteOnline;
        areDateValide = other.areDateValide;
        ultimaEroare = other.ultimaEroare;
    }
    return *this;
}

WeatherAPI::~WeatherAPI() {
    std::cout << "[LOG] Destructor WeatherAPI apelat.\n";
}

WeatherAPI& WeatherAPI::operator+=(int secundeTrecute) {
    if (secundeTrecute <= 0) {
        return *this;
    }
    const int maxInt = std::numeric_limits<int>::max();
    if (vechimeDateSecunde > maxInt - secundeTrecute) {
        vechimeDateSecunde = maxInt;
    } else {
        vechimeDateSecunde += secundeTrecute;
    }
    return *this;
}

void WeatherAPI::actualizeazaLocatie(double lat_, double lon_, const std::string& oras_) {
    if (std::isfinite(lat_) && lat_ >= -90.0 && lat_ <= 90.0) {
        latitudine = lat_;
    }
    if (std::isfinite(lon_) && lon_ >= -180.0 && lon_ <= 180.0) {
        longitudine = lon_;
    }
    if (!oras_.empty()) {
        oras = oras_;
    }
}

bool WeatherAPI::actualizeazaDateMeteo(double tempExtC_,
                                       double umidExt_,
                                       double presiuneP0Hpa_,
                                       double vantKmh_,
                                       double uvExtern_,
                                       double aqiExt_,
                                       StareMeteo stare_,
                                       int vechimeSec_) {
    if (!std::isfinite(tempExtC_) || tempExtC_ < TEMP_MIN_C || tempExtC_ > TEMP_MAX_C) {
        ultimaEroare = "Temperatura exterioara invalida.";
        return false;
    }
    if (!std::isfinite(umidExt_) || umidExt_ < 0.0 || umidExt_ > 100.0) {
        ultimaEroare = "Umiditatea exterioara invalida.";
        return false;
    }
    if (!std::isfinite(presiuneP0Hpa_) ||
        presiuneP0Hpa_ < PRESIUNE_MIN_HPA || presiuneP0Hpa_ > PRESIUNE_MAX_HPA) {
        ultimaEroare = "Presiunea la nivelul marii (P0) este invalida.";
        return false;
    }
    if (!std::isfinite(vantKmh_) || vantKmh_ < 0.0) {
        ultimaEroare = "Viteza vantului este invalida.";
        return false;
    }
    if (!std::isfinite(uvExtern_) || uvExtern_ < 0.0 || uvExtern_ > UV_MAX) {
        ultimaEroare = "Indicele UV extern este invalid.";
        return false;
    }
    if (!std::isfinite(aqiExt_) || aqiExt_ < 0.0 || aqiExt_ > AQI_MAX) {
        ultimaEroare = "Valoarea AQI externa este invalida.";
        return false;
    }

    tempExterioaraC = tempExtC_;
    umiditateExterioara = umidExt_;
    presiuneNivelMareHpa = presiuneP0Hpa_;
    vitezaVantKmh = vantKmh_;
    indiceUVExtern = uvExtern_;
    aqiExterior = aqiExt_;
    stareMeteo = stare_;
    vechimeDateSecunde = (vechimeSec_ < 0) ? 0 : vechimeSec_;
    esteOnline = true;
    areDateValide = true;
    ultimaEroare.clear();
    return true;
}

bool WeatherAPI::parseazaRaspunsSimplificat(const std::string& payload) {
    if (trimText(payload).empty()) {
        ultimaEroare = "Raspuns WeatherAPI gol.";
        return false;
    }

    bool areTemp = false;
    bool areHum = false;
    bool areP0 = false;

    double tempNou = 0.0;
    double humNou = 0.0;
    double p0Nou = PRESIUNE_STANDARD_HPA;
    double windNou = 0.0;
    double uvNou = 0.0;
    double aqiNou = 0.0;
    StareMeteo stareNoua = StareMeteo::NECUNOSCUT;

    std::istringstream iss(payload);
    std::string pereche;
    while (std::getline(iss, pereche, ';')) {
        const std::size_t posEgal = pereche.find('=');
        if (posEgal == std::string::npos) {
            continue;
        }

        const std::string cheie = toUpperText(trimText(pereche.substr(0, posEgal)));
        const std::string val = trimText(pereche.substr(posEgal + 1));

        if (cheie == "COND") {
            stareNoua = stringToStareMeteo(val);
            continue;
        }

        double numeric = 0.0;
        if (!incearcaParseDouble(val, numeric)) {
            ultimaEroare = "Valoare numerica invalida pentru campul: " + cheie;
            return false;
        }

        if (cheie == "TEMP") {
            tempNou = numeric;
            areTemp = true;
        } else if (cheie == "HUM") {
            humNou = numeric;
            areHum = true;
        } else if (cheie == "P0") {
            p0Nou = numeric;
            areP0 = true;
        } else if (cheie == "WIND") {
            windNou = numeric;
        } else if (cheie == "UV") {
            uvNou = numeric;
        } else if (cheie == "AQI") {
            aqiNou = numeric;
        }
    }

    if (!areTemp || !areHum || !areP0) {
        ultimaEroare = "Campuri obligatorii lipsa in raspunsul meteo (temp, hum, p0).";
        return false;
    }

    return actualizeazaDateMeteo(tempNou, humNou, p0Nou, windNou, uvNou, aqiNou, stareNoua, 0);
}

void WeatherAPI::seteazaOffline(const std::string& motiv) {
    esteOnline = false;
    ultimaEroare = motiv;
}

void WeatherAPI::actualizeazaVechimeDate(int secunde) {
    vechimeDateSecunde = (secunde < 0) ? 0 : secunde;
}

bool WeatherAPI::suntDateValideSiProaspete() const {
    return areDateValide && (vechimeDateSecunde <= MAX_VECHIME_CACHE_SEC);
}

double WeatherAPI::getPresiuneReferintaHpa() const {
    if (suntDateValideSiProaspete()) {
        return presiuneNivelMareHpa;
    }
    return PRESIUNE_STANDARD_HPA;
}

double WeatherAPI::calculeazaDiferentaTemperatura(const SenzorTemperatura& senzorTemp) const {
    if (!suntDateValideSiProaspete() || !senzorTemp.getEsteActiv()) {
        return 0.0;
    }
    return senzorTemp.getValoareCurenta() - tempExterioaraC;
}

double WeatherAPI::calculeazaAltitudineCalibrata(const SenzorAQI& senzorAQI) const {
    return senzorAQI.calculeazaAltitudineEstimata(getPresiuneReferintaHpa());
}

bool WeatherAPI::esteRiscPolei() const {
    if (!suntDateValideSiProaspete()) {
        return false;
    }
    const bool precipitatiiSauUmiditate =
        (stareMeteo == StareMeteo::PLOAIE) ||
        (stareMeteo == StareMeteo::NINSOARE) ||
        (stareMeteo == StareMeteo::CEATA) ||
        (umiditateExterioara >= 80.0);
    return (tempExterioaraC <= PRAG_POLEI_C) && precipitatiiSauUmiditate;
}

bool WeatherAPI::recomandaAerisire(const SenzorAQI& senzorAQI) const {
    if (!senzorAQI.getEsteActiv() || !senzorAQI.esteInStareCritica()) {
        return false;
    }
    if (!suntDateValideSiProaspete()) {
        return false;
    }
    const bool vremeFavorabila =
        (stareMeteo != StareMeteo::PLOAIE) &&
        (stareMeteo != StareMeteo::FURTUNA) &&
        (stareMeteo != StareMeteo::NINSOARE);
    return (aqiExterior < PRAG_AQI_EXTERIOR_POLUAT) && vremeFavorabila;
}

std::string WeatherAPI::recomandaVentilatie(const SenzorAQI& senzorAQI) const {
    if (!senzorAQI.getEsteActiv()) {
        return "INFO (Ventilatie): Senzorul AQI este inactiv.";
    }
    if (!suntDateValideSiProaspete()) {
        if (senzorAQI.esteInStareCritica()) {
            return "INFO (Ventilatie - offline): Calitate slaba in habitaclu; verificati manual daca aerul exterior este curat.";
        }
        return "INFO (Ventilatie - offline): Date meteo indisponibile/expirate; aerul interior este in limite.";
    }

    const bool precipitatii =
        (stareMeteo == StareMeteo::PLOAIE) ||
        (stareMeteo == StareMeteo::FURTUNA) ||
        (stareMeteo == StareMeteo::NINSOARE);

    if (senzorAQI.esteInStareCritica()) {
        if (aqiExterior >= PRAG_AQI_EXTERIOR_POLUAT) {
            return "ATENTIE VOCAL (WeatherAPI + AQI): Aer poluat atat in interior cat si in exterior. Activati recircularea!";
        }
        if (precipitatii) {
            return "ATENTIE VOCAL (WeatherAPI + AQI): Aer incarcat in habitaclu, dar afara sunt precipitatii. Folositi ventilatia cu AC/dezaburire.";
        }
        return "ATENTIE VOCAL (WeatherAPI + AQI): Aerul exterior este curat (" +
               std::to_string(static_cast<int>(std::round(aqiExterior))) +
               " AQI). Deschideti geamul pentru aerisire!";
    }

    if (aqiExterior >= PRAG_AQI_EXTERIOR_POLUAT) {
        return "INFO (WeatherAPI): Poluare ridicata in exterior (" +
               std::to_string(static_cast<int>(std::round(aqiExterior))) +
               " AQI). Se recomanda recirculare preventiva.";
    }
    return "INFO (WeatherAPI + AQI): Calitatea aerului este buna atat in habitaclu, cat si in exterior.";
}

std::string WeatherAPI::valideazaUVCuExterior(const SenzorUV& senzorUV) const {
    if (!suntDateValideSiProaspete() || !senzorUV.getEsteActiv()) {
        return "INFO (WeatherAPI + UV): Validare indisponibila (date meteo lipsa/expirate sau senzor inactiv).";
    }

    const double uvIntern = senzorUV.getValoareCurenta();
    if (indiceUVExtern >= 5.0 && uvIntern <= indiceUVExtern * 0.35) {
        return "INFO (WeatherAPI + UV): Filtrare UV eficienta a geamurilor confirmata (exterior " +
               std::to_string(static_cast<int>(std::round(indiceUVExtern))) + " UVI vs. interior " +
               std::to_string(static_cast<int>(std::round(uvIntern))) + " UVI).";
    }
    if (uvIntern > indiceUVExtern + 1.5) {
        return "ATENTIE (WeatherAPI + UV): Citirea interna depaseste prognoza UV. Verificati calibrarea LTR390 sau actualizati datele meteo.";
    }
    return "INFO (WeatherAPI + UV): Valorile UV din interior si din prognoza sunt coerente.";
}

std::string WeatherAPI::genereazaAvertizareMeteo(const SenzorTemperatura& senzorTemp,
                                                 const SenzorUmiditate& senzorUmid,
                                                 const SenzorAQI& senzorAQI) const {
    if (!suntDateValideSiProaspete()) {
        return "INFO (WeatherAPI): Date meteo offline sau expirate; se foloseste presiunea standard (1013.25 hPa).";
    }
    if (esteRiscPolei()) {
        return "ATENTIE VOCAL (WeatherAPI): Risc de polei in " + oras + " (" +
               std::to_string(static_cast<int>(std::round(tempExterioaraC))) + " C, " +
               getDescriereStareMeteo() + "). Reduceti viteza si mariti distanta!";
    }
    if (stareMeteo == StareMeteo::FURTUNA || stareMeteo == StareMeteo::CEATA) {
        return "ATENTIE VOCAL (WeatherAPI): Conditii meteo dificile (" + getDescriereStareMeteo() +
               "). Ajustati viteza si iluminatul.";
    }
    if (senzorTemp.getEsteActiv() && senzorUmid.getEsteActiv() &&
        senzorUmid.areRiscDeCondens(senzorTemp) &&
        (stareMeteo == StareMeteo::PLOAIE || umiditateExterioara >= 80.0)) {
        return "ATENTIE VOCAL (WeatherAPI + T&H): Umiditate exterioara ridicata si risc de aburire a parbrizului. Porniti dezaburirea.";
    }
    if (senzorAQI.esteInStareCritica()) {
        return recomandaVentilatie(senzorAQI);
    }
    return "Conditiile meteo din " + oras + " sunt normale (" + getDescriereStareMeteo() + ").";
}

void WeatherAPI::afiseazaStare() const {
    std::cout << *this << "\n";
    if (!ultimaEroare.empty()) {
        std::cout << "  [WeatherAPI] Ultima eroare: " << ultimaEroare << "\n";
    }
}

const std::string& WeatherAPI::getOras() const { return oras; }
double WeatherAPI::getLatitudine() const { return latitudine; }
double WeatherAPI::getLongitudine() const { return longitudine; }
double WeatherAPI::getTempExterioaraC() const { return tempExterioaraC; }
double WeatherAPI::getUmiditateExterioara() const { return umiditateExterioara; }
double WeatherAPI::getPresiuneNivelMareHpa() const { return presiuneNivelMareHpa; }
double WeatherAPI::getVitezaVantKmh() const { return vitezaVantKmh; }
double WeatherAPI::getIndiceUVExtern() const { return indiceUVExtern; }
double WeatherAPI::getAqiExterior() const { return aqiExterior; }
WeatherAPI::StareMeteo WeatherAPI::getStareMeteo() const { return stareMeteo; }
std::string WeatherAPI::getDescriereStareMeteo() const { return stareMeteoToString(stareMeteo); }
int WeatherAPI::getVechimeDateSecunde() const { return vechimeDateSecunde; }
bool WeatherAPI::getEsteOnline() const { return esteOnline; }
bool WeatherAPI::getAreDateValide() const { return areDateValide; }
const std::string& WeatherAPI::getUltimaEroare() const { return ultimaEroare; }

// Compara continutul meteo (locatie + date masurate), ignorand vechimea cache-ului
bool operator==(const WeatherAPI& lhs, const WeatherAPI& rhs) {
    return lhs.getOras() == rhs.getOras() &&
           aproapeEgale(lhs.getLatitudine(), rhs.getLatitudine()) &&
           aproapeEgale(lhs.getLongitudine(), rhs.getLongitudine()) &&
           lhs.getAreDateValide() == rhs.getAreDateValide() &&
           lhs.getStareMeteo() == rhs.getStareMeteo() &&
           aproapeEgale(lhs.getTempExterioaraC(), rhs.getTempExterioaraC()) &&
           aproapeEgale(lhs.getUmiditateExterioara(), rhs.getUmiditateExterioara()) &&
           aproapeEgale(lhs.getPresiuneNivelMareHpa(), rhs.getPresiuneNivelMareHpa()) &&
           aproapeEgale(lhs.getVitezaVantKmh(), rhs.getVitezaVantKmh()) &&
           aproapeEgale(lhs.getIndiceUVExtern(), rhs.getIndiceUVExtern()) &&
           aproapeEgale(lhs.getAqiExterior(), rhs.getAqiExterior());
}

std::ostream& operator<<(std::ostream& os, const WeatherAPI& api) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    oss << "[WeatherAPI] Oras: " << api.getOras()
        << " (" << api.getLatitudine() << ", " << api.getLongitudine() << ")"
        << " | Online: " << (api.getEsteOnline() ? "DA" : "NU")
        << " | Valide/Proaspete: " << (api.suntDateValideSiProaspete() ? "DA" : "NU")
        << " | Starea: " << api.getDescriereStareMeteo();
    if (api.getAreDateValide()) {
        oss << " | T_ext: " << api.getTempExterioaraC() << " C"
            << " | RH_ext: " << api.getUmiditateExterioara() << "%"
            << " | P0: " << api.getPresiuneNivelMareHpa() << " hPa"
            << " | Vant: " << api.getVitezaVantKmh() << " km/h"
            << " | UV_ext: " << api.getIndiceUVExtern()
            << " | AQI_ext: " << api.getAqiExterior()
            << " | Vechime: " << api.getVechimeDateSecunde() << " s";
    }
    os << oss.str();
    return os;
}

std::istream& operator>>(std::istream& is, WeatherAPI& api) {
    std::string payload;
    if (!(is >> payload)) {
        return is;
    }
    if (!api.parseazaRaspunsSimplificat(payload)) {
        is.setstate(std::ios::failbit);
    }
    return is;
}