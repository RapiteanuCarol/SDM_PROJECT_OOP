#ifndef UNITATE_CENTRALA_H
#define UNITATE_CENTRALA_H

#include "BufferCircular.h"
#include "MemorieSD.h"
#include "ModulGPS.h"
#include "ModulRTC.h"
#include "Senzor.h"
#include "SenzorAQI.h"
#include "SenzorIluminat.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"
#include "SenzorTemperatura.h"
#include "SenzorUV.h"
#include "SenzorUmiditate.h"
#include "WeatherAPI.h"
#include <cstddef>
#include <cstdint>
#include <map>
#include <ostream>
#include <string>
#include <vector>

class UnitateCentrala {
public:
    enum class PrioritateAlerta {
        INFO = 0,
        LOW = 1,     // confort, faruri/tunel, mentenanta RTC+IMU
        MEDIUM = 2,  // risc condens, poluare moderata, uzura suspensie, UV/efect de sera, zgomot FFT
        HIGH = 3     // siguranta critica: polei, furtuna/ceata, franare brusca, IAQ sever/extrem
    };

    struct Alerta {
        PrioritateAlerta prioritate;
        std::string sursa;
        std::string mesaj;
    };

    static constexpr double COOLDOWN_TTS_DEFAULT_SEC = 10.0;
    static constexpr std::size_t MAX_ISTORIC_ALERTE = 10;

private:
    std::string numeSistem;
    bool sistemActiv;

    // Compozitie: unitatea centrala detine subsistemele SD si WeatherAPI
    MemorieSD memorieSD;
    WeatherAPI weatherAPI;

    // Agregare: referinte ne-detinatoare catre senzorii conectati
    SenzorTemperatura* senzorTemp;
    SenzorUmiditate* senzorUmid;
    SenzorIMU* senzorIMU;
    SenzorPresiuneSonora* senzorMic;
    ModulGPS* modulGPS;
    ModulRTC* modulRTC;
    SenzorIluminat* senzorIluminat;
    SenzorUV* senzorUV;
    SenzorAQI* senzorAQI;
    std::vector<Senzor*> listaSenzori;

    // Control anti-spam TTS (cooldown + preemptiune pentru alerte HIGH)
    double cooldownTTSSec;
    double timpUltimaRostireSec;
    bool areUltimaRostire;
    PrioritateAlerta ultimaPrioritateEmisa;
    std::string ultimulMesajTTS;
    std::vector<Alerta> alerteActive;

    // Al doilea & al treilea container STL (deque via BufferCircular + map)
    BufferCircular<Alerta> istoricAlerteTTS;
    std::map<std::string, int> statisticiAlertePeSursa;

    int totalMesajeTTSEmise;
    int totalAlerteSuprimateCooldown;

    static std::uint8_t calculeazaChecksumXOR(const std::string& corp);
    void actualizeazaListaSenzori();

public:
    // Constructori supraincarcati (evita obiecte temporare la apelul implicit)
    explicit UnitateCentrala(const std::string& numeSistem_ = "SDM Auto Assistant",
                             double cooldownTTSSec_ = COOLDOWN_TTS_DEFAULT_SEC);
    UnitateCentrala(const std::string& numeSistem_,
                    double cooldownTTSSec_,
                    const MemorieSD& memorieSD_,
                    const WeatherAPI& weatherAPI_);
    UnitateCentrala(const UnitateCentrala& other);
    UnitateCentrala& operator=(const UnitateCentrala& other);
    ~UnitateCentrala();

    void conecteazaSenzori(SenzorTemperatura* temp_,
                           SenzorUmiditate* umid_,
                           SenzorIMU* imu_,
                           SenzorPresiuneSonora* mic_,
                           ModulGPS* gps_,
                           ModulRTC* rtc_,
                           SenzorIluminat* iluminat_,
                           SenzorUV* uv_,
                           SenzorAQI* aqi_);

    // Evalueaza toate subsistemele si returneaza alertele sortate descrescator (lambda)
    std::vector<Alerta> evalueazaAlerte() const;

    // Ruleaza un ciclu complet: evaluare alerte, decizie TTS (cooldown/preemptiune) si logare SD
    Alerta executaCiclu(double timpCurentSec, bool& aEmisTTS, bool salveazaPeSD = true);

    // 3 metode specifice temei bazate pe upcast (vector<Senzor*>) si downcast (dynamic_cast)
    int optimizeazaSenzoriOpticiPentruSoare();
    double calculeazaScorRiscAmbiental() const;
    std::vector<std::string> genereazaRecomandariCalibrare() const;

    // Interogari STL cu lambda (count_if / copy_if)
    std::size_t numaraAlerteCelPutin(PrioritateAlerta pragMin) const;
    std::vector<Senzor*> getSenzoriCritici() const;

    // Format telemetrie UART Bridge (ESP32 -> Raspberry Pi): "$TS=...;S1=...*XX"
    std::string genereazaPachetUART() const;
    static bool valideazaChecksumUART(const std::string& pachet);

    void afiseazaPanouUI() const;
    void afiseazaStatisticiAlerte() const;
    bool opresteInSiguranta();

    static std::string prioritateToString(PrioritateAlerta prioritate);

    MemorieSD& getMemorieSD();
    const MemorieSD& getMemorieSD() const;
    WeatherAPI& getWeatherAPI();
    const WeatherAPI& getWeatherAPI() const;
    bool getSistemActiv() const;
    double getCooldownTTSSec() const;
    void setCooldownTTSSec(double secunde);
    std::string getUltimulMesajTTS() const;
    PrioritateAlerta getUltimaPrioritateEmisa() const;
    int getTotalMesajeTTSEmise() const;
    int getTotalAlerteSuprimateCooldown() const;
    const std::vector<Alerta>& getAlerteActive() const;
    const BufferCircular<Alerta>& getIstoricAlerteTTS() const;
    const std::map<std::string, int>& getStatisticiAlertePeSursa() const;
};

// Operator non-membru pentru afisarea unei alerte (utilizat si de BufferCircular<Alerta>)
std::ostream& operator<<(std::ostream& os, const UnitateCentrala::Alerta& alerta);

#endif