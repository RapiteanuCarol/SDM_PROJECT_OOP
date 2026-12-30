#ifndef UNITATE_CENTRALA_H
#define UNITATE_CENTRALA_H

#include "BufferCircular.h"
#include "DesignPatterns.h"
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
#include <memory>
#include <string>
#include <vector>

class UnitateCentrala {
public:
    using PrioritateAlerta = ::PrioritateAlerta;
    using Alerta = ::Alerta;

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

    // Containere STL suplimentare (deque via BufferCircular + map)
    BufferCircular<Alerta> istoricAlerteTTS;
    std::map<std::string, int> statisticiAlertePeSursa;

    // Design Patterns: Strategy (detinut prin unique_ptr) & Observer (ne-detinator)
    std::unique_ptr<IStrategiePrioritizare> strategiePrioritizare;
    std::vector<IObservatorAlerta*> observatori;

    int totalMesajeTTSEmise;
    int totalAlerteSuprimateCooldown;

    static std::uint8_t calculeazaChecksumXOR(const std::string& corp);
    void actualizeazaListaSenzori();
    void notificaObservatori(const Alerta& alerta, double timpSec) const;

public:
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

    // Management Strategy si Observer
    void setStrategiePrioritizare(std::unique_ptr<IStrategiePrioritizare> strategieNoua);
    std::string getNumeStrategiePrioritizare() const;
    void adaugaObservator(IObservatorAlerta* obs);
    void eliminaObservator(IObservatorAlerta* obs);
    std::size_t getNumarObservatori() const noexcept;
    void reseteazaCooldownTTS() noexcept;

    // Evalueaza toate subsistemele si sorteaza alertele conform strategiei active
    std::vector<Alerta> evalueazaAlerte() const;

    // Ruleaza un ciclu complet: evaluare alerte, decizie TTS (cooldown/preemptiune), Observer si SD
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
    const std::string& getUltimulMesajTTS() const;
    PrioritateAlerta getUltimaPrioritateEmisa() const;
    int getTotalMesajeTTSEmise() const;
    int getTotalAlerteSuprimateCooldown() const;
    const std::vector<Alerta>& getAlerteActive() const;
    const BufferCircular<Alerta>& getIstoricAlerteTTS() const;
    const std::map<std::string, int>& getStatisticiAlertePeSursa() const;
};

#endif