#include "UnitateCentrala.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
bool comparaPrioritateDesc(const UnitateCentrala::Alerta& a,
                           const UnitateCentrala::Alerta& b) {
    return static_cast<int>(a.prioritate) > static_cast<int>(b.prioritate);
}
} // namespace

UnitateCentrala::UnitateCentrala(const std::string& numeSistem_,
                                 double cooldownTTSSec_,
                                 const MemorieSD& memorieSD_,
                                 const WeatherAPI& weatherAPI_)
    : numeSistem(numeSistem_.empty() ? "SDM Auto Assistant" : numeSistem_),
      sistemActiv(true),
      memorieSD(memorieSD_),
      weatherAPI(weatherAPI_),
      senzorTemp(nullptr),
      senzorUmid(nullptr),
      senzorIMU(nullptr),
      senzorMic(nullptr),
      modulGPS(nullptr),
      modulRTC(nullptr),
      senzorIluminat(nullptr),
      senzorUV(nullptr),
      senzorAQI(nullptr),
      listaSenzori(),
      cooldownTTSSec((std::isfinite(cooldownTTSSec_) && cooldownTTSSec_ >= 0.0)
                         ? cooldownTTSSec_
                         : COOLDOWN_TTS_DEFAULT_SEC),
      timpUltimaRostireSec(0.0),
      areUltimaRostire(false),
      ultimaPrioritateEmisa(PrioritateAlerta::INFO),
      ultimulMesajTTS(""),
      alerteActive(),
      totalMesajeTTSEmise(0),
      totalAlerteSuprimateCooldown(0) {}

UnitateCentrala::UnitateCentrala(const UnitateCentrala& other)
    : numeSistem(other.numeSistem),
      sistemActiv(other.sistemActiv),
      memorieSD(other.memorieSD),
      weatherAPI(other.weatherAPI),
      senzorTemp(other.senzorTemp),
      senzorUmid(other.senzorUmid),
      senzorIMU(other.senzorIMU),
      senzorMic(other.senzorMic),
      modulGPS(other.modulGPS),
      modulRTC(other.modulRTC),
      senzorIluminat(other.senzorIluminat),
      senzorUV(other.senzorUV),
      senzorAQI(other.senzorAQI),
      listaSenzori(other.listaSenzori),
      cooldownTTSSec(other.cooldownTTSSec),
      timpUltimaRostireSec(other.timpUltimaRostireSec),
      areUltimaRostire(other.areUltimaRostire),
      ultimaPrioritateEmisa(other.ultimaPrioritateEmisa),
      ultimulMesajTTS(other.ultimulMesajTTS),
      alerteActive(other.alerteActive),
      totalMesajeTTSEmise(other.totalMesajeTTSEmise),
      totalAlerteSuprimateCooldown(other.totalAlerteSuprimateCooldown) {}

UnitateCentrala& UnitateCentrala::operator=(const UnitateCentrala& other) {
    if (this != &other) {
        numeSistem = other.numeSistem;
        sistemActiv = other.sistemActiv;
        memorieSD = other.memorieSD;
        weatherAPI = other.weatherAPI;
        senzorTemp = other.senzorTemp;
        senzorUmid = other.senzorUmid;
        senzorIMU = other.senzorIMU;
        senzorMic = other.senzorMic;
        modulGPS = other.modulGPS;
        modulRTC = other.modulRTC;
        senzorIluminat = other.senzorIluminat;
        senzorUV = other.senzorUV;
        senzorAQI = other.senzorAQI;
        listaSenzori = other.listaSenzori;
        cooldownTTSSec = other.cooldownTTSSec;
        timpUltimaRostireSec = other.timpUltimaRostireSec;
        areUltimaRostire = other.areUltimaRostire;
        ultimaPrioritateEmisa = other.ultimaPrioritateEmisa;
        ultimulMesajTTS = other.ultimulMesajTTS;
        alerteActive = other.alerteActive;
        totalMesajeTTSEmise = other.totalMesajeTTSEmise;
        totalAlerteSuprimateCooldown = other.totalAlerteSuprimateCooldown;
    }
    return *this;
}

UnitateCentrala::~UnitateCentrala() {
    if (sistemActiv) {
        opresteInSiguranta();
    }
    std::cout << "[LOG] Destructor UnitateCentrala apelat.\n";
}

std::uint8_t UnitateCentrala::calculeazaChecksumXOR(const std::string& corp) {
    std::uint8_t checksum = 0;
    for (std::size_t i = 0; i < corp.size(); ++i) {
        checksum = static_cast<std::uint8_t>(checksum ^ static_cast<std::uint8_t>(corp[i]));
    }
    return checksum;
}

void UnitateCentrala::actualizeazaListaSenzori() {
    listaSenzori.clear();
    Senzor* candidati[] = {
        senzorTemp, senzorUmid, senzorIMU, senzorMic,
        modulGPS, modulRTC, senzorIluminat, senzorUV, senzorAQI
    };
    for (std::size_t i = 0; i < sizeof(candidati) / sizeof(candidati[0]); ++i) {
        if (candidati[i] != nullptr) {
            listaSenzori.push_back(candidati[i]);
        }
    }
}

void UnitateCentrala::conecteazaSenzori(SenzorTemperatura* temp_,
                                        SenzorUmiditate* umid_,
                                        SenzorIMU* imu_,
                                        SenzorPresiuneSonora* mic_,
                                        ModulGPS* gps_,
                                        ModulRTC* rtc_,
                                        SenzorIluminat* iluminat_,
                                        SenzorUV* uv_,
                                        SenzorAQI* aqi_) {
    senzorTemp = temp_;
    senzorUmid = umid_;
    senzorIMU = imu_;
    senzorMic = mic_;
    modulGPS = gps_;
    modulRTC = rtc_;
    senzorIluminat = iluminat_;
    senzorUV = uv_;
    senzorAQI = aqi_;
    actualizeazaListaSenzori();
}

std::string UnitateCentrala::prioritateToString(PrioritateAlerta prioritate) {
    switch (prioritate) {
        case PrioritateAlerta::HIGH:   return "HIGH";
        case PrioritateAlerta::MEDIUM: return "MEDIUM";
        case PrioritateAlerta::LOW:    return "LOW";
        case PrioritateAlerta::INFO:
        default:                       return "INFO";
    }
}

std::vector<UnitateCentrala::Alerta> UnitateCentrala::evalueazaAlerte() const {
    std::vector<Alerta> alerte;

    // 1. Siguranta meteo externa (Polei, Furtuna, Ceata)
    if (weatherAPI.suntDateValideSiProaspete()) {
        const WeatherAPI::StareMeteo stare = weatherAPI.getStareMeteo();
        if (weatherAPI.esteRiscPolei()) {
            alerte.push_back({
                PrioritateAlerta::HIGH,
                "WeatherAPI (Polei)",
                "ATENTIE VOCAL (WeatherAPI): Risc de polei in " + weatherAPI.getOras() +
                    " (" + std::to_string(static_cast<int>(std::round(weatherAPI.getTempExterioaraC()))) +
                    " C, " + weatherAPI.getDescriereStareMeteo() + "). Reduceti viteza si mariti distanta!"
            });
        } else if (stare == WeatherAPI::StareMeteo::FURTUNA ||
                   stare == WeatherAPI::StareMeteo::CEATA) {
            alerte.push_back({
                PrioritateAlerta::HIGH,
                "WeatherAPI (Meteo)",
                "ATENTIE VOCAL (WeatherAPI): Conditii meteo dificile (" +
                    weatherAPI.getDescriereStareMeteo() + "). Ajustati viteza si iluminatul."
            });
        }
    }

    // 2. Fuziune Dinamica GPS + IMU (Franare brusca = HIGH, Uzura = MEDIUM)
    if (modulGPS != nullptr && senzorIMU != nullptr &&
        modulGPS->getEsteActiv() && senzorIMU->getEsteActiv()) {
        const std::string msgDinamic = modulGPS->analizeazaFuziuneDinamica(*senzorIMU);
        if (msgDinamic.find("Franare brusca") != std::string::npos) {
            alerte.push_back({PrioritateAlerta::HIGH, "GPS+IMU", msgDinamic});
        } else if (msgDinamic.find("ATENTIE VOCAL") != std::string::npos) {
            alerte.push_back({PrioritateAlerta::MEDIUM, "GPS+IMU", msgDinamic});
        }
    }

    // 3. Calitate Aer BME680 + WeatherAPI (IAQ >= 251 = HIGH, 151..250 = MEDIUM)
    if (senzorAQI != nullptr && senzorAQI->getEsteActiv() && senzorAQI->esteInStareCritica()) {
        const PrioritateAlerta prio =
            (senzorAQI->getValoareCurenta() >= 251.0)
                ? PrioritateAlerta::HIGH
                : PrioritateAlerta::MEDIUM;
        alerte.push_back({
            prio,
            "AQI+WeatherAPI",
            weatherAPI.recomandaVentilatie(*senzorAQI)
        });
    }

    // 4. Microclimat T&H (Condens = MEDIUM, Temperatura/Umiditate critica = LOW)
    if (senzorTemp != nullptr && senzorUmid != nullptr &&
        senzorTemp->getEsteActiv() && senzorUmid->getEsteActiv()) {
        if (senzorUmid->areRiscDeCondens(*senzorTemp)) {
            alerte.push_back({
                PrioritateAlerta::MEDIUM,
                "Microclimat T&H",
                senzorUmid->genereazaSfatMicroclimat(*senzorTemp)
            });
        } else if (senzorTemp->esteInStareCritica() || senzorUmid->esteInStareCritica()) {
            alerte.push_back({
                PrioritateAlerta::LOW,
                "Microclimat T&H",
                senzorUmid->genereazaSfatMicroclimat(*senzorTemp)
            });
        }
    }

    // 5. Fuziune Solara UV + Iluminat + Temperatura
    if (senzorUV != nullptr && senzorIluminat != nullptr && senzorTemp != nullptr &&
        senzorUV->getEsteActiv() && senzorIluminat->getEsteActiv() && senzorTemp->getEsteActiv()) {
        const std::string msgSolar =
            senzorUV->analizeazaFuziuneSolara(*senzorIluminat, *senzorTemp);
        if (msgSolar.find("ATENTIE VOCAL") != std::string::npos) {
            alerte.push_back({PrioritateAlerta::MEDIUM, "UV+Lux+Temp", msgSolar});
        }
    }

    // 6. Presiune Sonora (FFT)
    if (senzorMic != nullptr && senzorMic->getEsteActiv() && senzorMic->esteInStareCritica()) {
        alerte.push_back({
            PrioritateAlerta::MEDIUM,
            "Microfon FFT",
            senzorMic->genereazaMesajVocal()
        });
    }

    // 7. Iluminat (Mod Noapte / Tunel)
    if (senzorIluminat != nullptr && senzorIluminat->getEsteActiv() &&
        senzorIluminat->esteModNoapte()) {
        alerte.push_back({
            PrioritateAlerta::LOW,
            "Iluminat",
            senzorIluminat->genereazaMesajVocal()
        });
    }

    // 8. Mentenanta temporala RTC + IMU
    if (modulRTC != nullptr && senzorIMU != nullptr &&
        modulRTC->getEsteActiv() && senzorIMU->getEsteActiv()) {
        const std::string msgUzura = modulRTC->analizeazaImbatranireComponente(*senzorIMU);
        if (msgUzura.find("ATENTIE VOCAL") != std::string::npos) {
            alerte.push_back({PrioritateAlerta::LOW, "RTC+IMU", msgUzura});
        }
    }

    std::stable_sort(alerte.begin(), alerte.end(), comparaPrioritateDesc);
    return alerte;
}

UnitateCentrala::Alerta UnitateCentrala::executaCiclu(double timpCurentSec,
                                                      bool& aEmisTTS,
                                                      bool salveazaPeSD) {
    aEmisTTS = false;
    if (!sistemActiv) {
        return {PrioritateAlerta::INFO, "Sistem", "Sistem oprit."};
    }

    if (salveazaPeSD && modulRTC != nullptr && memorieSD.getEsteMontat()) {
        memorieSD.inregistreazaSnapshotCSV(*modulRTC, listaSenzori);
    }

    alerteActive = evalueazaAlerte();
    if (alerteActive.empty()) {
        return {PrioritateAlerta::INFO, "Sistem", "Toti parametrii sunt in limite normale."};
    }

    const Alerta& principala = alerteActive[0];
    const bool cooldownExpirat =
        !areUltimaRostire || ((timpCurentSec - timpUltimaRostireSec) >= cooldownTTSSec);
    const bool preemptiuneUrgenta =
        areUltimaRostire &&
        (static_cast<int>(principala.prioritate) > static_cast<int>(ultimaPrioritateEmisa)) &&
        (principala.prioritate == PrioritateAlerta::HIGH);

    if (cooldownExpirat || preemptiuneUrgenta) {
        aEmisTTS = true;
        areUltimaRostire = true;
        timpUltimaRostireSec = timpCurentSec;
        ultimaPrioritateEmisa = principala.prioritate;
        ultimulMesajTTS = principala.mesaj;
        ++totalMesajeTTSEmise;
    } else {
        ++totalAlerteSuprimateCooldown;
    }

    return principala;
}

std::string UnitateCentrala::genereazaPachetUART() const {
    std::ostringstream corp;
    corp << std::fixed << std::setprecision(2);
    corp << "TS=" << ((modulRTC != nullptr) ? modulRTC->genereazaTimestamp() : "N/A");

    for (std::size_t i = 0; i < listaSenzori.size(); ++i) {
        const Senzor* s = listaSenzori[i];
        if (s != nullptr) {
            corp << ";S" << s->getId() << '=' << s->getValoareCurenta();
        }
    }

    const std::string corpStr = corp.str();
    const std::uint8_t checksum = calculeazaChecksumXOR(corpStr);

    std::ostringstream pachet;
    pachet << '$' << corpStr << '*'
           << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
           << static_cast<unsigned int>(checksum);
    return pachet.str();
}

bool UnitateCentrala::valideazaChecksumUART(const std::string& pachet) {
    if (pachet.size() < 5 || pachet[0] != '$') {
        return false;
    }
    const std::size_t posStea = pachet.rfind('*');
    if (posStea == std::string::npos || posStea <= 1 || (posStea + 3) != pachet.size()) {
        return false;
    }
    const std::string hexStr = pachet.substr(posStea + 1, 2);
    if (std::isxdigit(static_cast<unsigned char>(hexStr[0])) == 0 ||
        std::isxdigit(static_cast<unsigned char>(hexStr[1])) == 0) {
        return false;
    }

    const unsigned long primit = std::strtoul(hexStr.c_str(), nullptr, 16);
    const std::uint8_t calculat = calculeazaChecksumXOR(pachet.substr(1, posStea - 1));
    return static_cast<std::uint8_t>(primit) == calculat;
}

void UnitateCentrala::afiseazaPanouUI() const {
    const int lumUI =
        (senzorIluminat != nullptr) ? senzorIluminat->getLuminozitateRecomandataUI() : 70;
    const std::string modUI =
        (senzorIluminat != nullptr && senzorIluminat->esteModNoapte()) ? "NOAPTE" : "ZI";

    std::cout << "[UI - " << numeSistem << "] "
              << ((modulRTC != nullptr) ? modulRTC->genereazaTimestamp() : "N/A")
              << " | Tema: " << modUI << " (" << lumUI << "%)"
              << " | Senzori conectati: " << listaSenzori.size()
              << " | Alerte active: " << alerteActive.size()
              << " | TTS emise/suprimate: " << totalMesajeTTSEmise
              << '/' << totalAlerteSuprimateCooldown << "\n";

    if (senzorAQI != nullptr && weatherAPI.suntDateValideSiProaspete()) {
        std::cout << "  [UI] Altitudine calibrata (P0="
                  << weatherAPI.getPresiuneReferintaHpa() << " hPa): "
                  << weatherAPI.calculeazaAltitudineCalibrata(*senzorAQI) << " m"
                  << " | Meteo: " << weatherAPI.getDescriereStareMeteo() << "\n";
    }

    if (!alerteActive.empty()) {
        std::cout << "  [UI] Prioritate maxima [" << prioritateToString(alerteActive[0].prioritate)
                  << " - " << alerteActive[0].sursa << "]: " << alerteActive[0].mesaj << "\n";
    } else {
        std::cout << "  [UI] Stare sistem: Normal.\n";
    }
}

bool UnitateCentrala::opresteInSiguranta() {
    const bool okSD = memorieSD.pregatesteSafeShutdown();
    sistemActiv = false;
    return okSD;
}

MemorieSD& UnitateCentrala::getMemorieSD() { return memorieSD; }
const MemorieSD& UnitateCentrala::getMemorieSD() const { return memorieSD; }
WeatherAPI& UnitateCentrala::getWeatherAPI() { return weatherAPI; }
const WeatherAPI& UnitateCentrala::getWeatherAPI() const { return weatherAPI; }
bool UnitateCentrala::getSistemActiv() const { return sistemActiv; }
double UnitateCentrala::getCooldownTTSSec() const { return cooldownTTSSec; }

void UnitateCentrala::setCooldownTTSSec(double secunde) {
    if (std::isfinite(secunde) && secunde >= 0.0) {
        cooldownTTSSec = secunde;
    }
}

std::string UnitateCentrala::getUltimulMesajTTS() const { return ultimulMesajTTS; }
UnitateCentrala::PrioritateAlerta UnitateCentrala::getUltimaPrioritateEmisa() const {
    return ultimaPrioritateEmisa;
}
int UnitateCentrala::getTotalMesajeTTSEmise() const { return totalMesajeTTSEmise; }
int UnitateCentrala::getTotalAlerteSuprimateCooldown() const {
    return totalAlerteSuprimateCooldown;
}
const std::vector<UnitateCentrala::Alerta>& UnitateCentrala::getAlerteActive() const {
    return alerteActive;
}