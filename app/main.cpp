#include <exception>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "SenzorTemperatura.h"
#include "SenzorUmiditate.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"
#include "ModulGPS.h"
#include "ModulRTC.h"
#include "SenzorIluminat.h"
#include "SenzorUV.h"
#include "SenzorAQI.h"
#include "MemorieSD.h"
#include "WeatherAPI.h"
#include "UnitateCentrala.h"
#include "ExceptiiSistem.h"
#include "BufferCircular.h"

namespace {
void verificaMeteoStrict(WeatherAPI& meteo, const std::string& payload) {
    if (!meteo.parseazaRaspunsSimplificat(payload)) {
        throw EroareValidareDate(meteo.getUltimaEroare(), "WeatherAPI", 110);
    }
}

void verificaPachetUARTStrict(const std::string& pachet) {
    if (!UnitateCentrala::valideazaChecksumUART(pachet)) {
        throw EroareProtocolUART("Checksum XOR invalid pentru cadrul UART primit.", 301);
    }
}

void verificaScriereSDStrict(MemorieSD& sd,
                             const ModulRTC& rtc,
                             const std::vector<Senzor*>& senzori) {
    if (!sd.inregistreazaSnapshotCSV(rtc, senzori)) {
        throw EroareStocareSD(sd.getUltimaEroare(), 201);
    }
}

// Demonstreaza propagarea exceptiilor: nu prinde local, le lasa sa urce catre apelant
void proceseazaTelemetrieStrict(WeatherAPI& meteo,
                                const std::string& payloadMeteo,
                                const std::string& pachetUART) {
    verificaMeteoStrict(meteo, payloadMeteo);
    verificaPachetUARTStrict(pachetUART);
}
} // namespace

int main() {
    auto tempHabitaclu = std::make_unique<SenzorTemperatura>(1, "Temperatura Habitaclu", 35.0);
    auto umidHabitaclu = std::make_unique<SenzorUmiditate>(2, "Umiditate Habitaclu", 75.0);
    auto imu = std::make_unique<SenzorIMU>(3, "Unitate Inertiala (IMU)", 0.30);
    auto micFFT = std::make_unique<SenzorPresiuneSonora>(4, "Microfon FFT", 80.0);
    auto gps = std::make_unique<ModulGPS>(5, "Modul GPS", 130.0, 50.0);
    auto rtc = std::make_unique<ModulRTC>(6, "Modul RTC", 365.0, 0.08);
    auto iluminat = std::make_unique<SenzorIluminat>(7, "Iluminat Bord", 80.0, 300.0, 3);
    auto senzorUV = std::make_unique<SenzorUV>(8, "Senzor UV (LTR390)", 6.0);
    auto senzorAQI = std::make_unique<SenzorAQI>(9, "Calitate Aer (BME680)", 151.0);

    tempHabitaclu->actualizeazaValoare(20.0);
    umidHabitaclu->actualizeazaValoare(85.0);
    imu->actualizeazaDateComplete(0.10, 0.02, 4.0);
    micFFT->actualizeazaSpectruFFT(62.0, 250.0);
    gps->actualizeazaDateGPS(65.0, 44.4268, 26.1025);
    rtc->actualizeazaTimpSiUzura("2026-12-03", "10:39:00", 240.0);
    iluminat->actualizeazaValoare(450.0);
    senzorUV->actualizeazaDateUV(2875); // la Gain 18x, 18-bit (575 counts/UVI) -> 5.0 UVI
    senzorAQI->actualizeazaDateComplete(72.0, 2, 1004.5, 115000.0, 620.0, 0.8);

    std::cout << "=== STARE CURENTA SENZORI (POLIMORFISM) ===\n";
    std::vector<Senzor*> senzori = {
        tempHabitaclu.get(), umidHabitaclu.get(), imu.get(), micFFT.get(),
        gps.get(), rtc.get(), iluminat.get(), senzorUV.get(), senzorAQI.get()
    };
    for (const Senzor* s : senzori) {
        s->afiseazaStare();
    }

    std::cout << "\n=== TESTARE MICROCLIMAT (SHT31) ===\n";
    std::cout << "1. Variatie la prima citire 20.0 C (asteptat 0): "
              << tempHabitaclu->getVariatieTemperatura() << " C\n";

    tempHabitaclu->actualizeazaValoare(22.5);
    std::cout << "2. Variatie dupa citirea 22.5 C (asteptat 2.5): "
              << tempHabitaclu->getVariatieTemperatura() << " C\n";

    tempHabitaclu->actualizeazaValoare(150.0); // peste limita SHT31 (125 C) -> ignorat
    std::cout << "3. Dupa citire invalida 150.0 C (ramane 22.5): "
              << tempHabitaclu->getValoareCurenta() << " C\n";

    tempHabitaclu->actualizeazaValoare(20.0);
    std::cout << "4. Punct de roua (20 C, 85% RH): "
              << umidHabitaclu->getPunctDeRouaCurent(*tempHabitaclu) << " C\n";
    std::cout << "   Risc condens (margine implicita 2.0 C, asteptat NU): "
              << (umidHabitaclu->areRiscDeCondens(*tempHabitaclu) ? "DA" : "NU") << "\n";
    std::cout << "   Risc condens (margine custom 3.0 C, asteptat DA): "
              << (umidHabitaclu->areRiscDeCondens(*tempHabitaclu, 3.0) ? "DA" : "NU") << "\n";

    umidHabitaclu->actualizeazaValoare(92.0);
    std::cout << "5. La 20 C si 92% RH -> Punct de roua: "
              << umidHabitaclu->getPunctDeRouaCurent(*tempHabitaclu) << " C | "
              << umidHabitaclu->genereazaSfatMicroclimat(*tempHabitaclu) << "\n";

    std::cout << "\n=== TESTARE SENZOR ILUMINAT (GY-302 / BH1750) ===\n";
    std::cout << "1. Conversie raw 1200 -> "
              << SenzorIluminat::convertesteRawInLux(1200) << " lx (asteptat 1000)\n";

    iluminat->actualizeazaValoare(50.0);
    iluminat->actualizeazaValoare(50.0);
    iluminat->actualizeazaValoare(50.0); // 3 citiri consecutive < 80 lx
    std::cout << "2. Dupa 3x50 lx -> mod noapte: "
              << (iluminat->esteModNoapte() ? "DA" : "NU")
              << " | " << iluminat->genereazaMesajVocal() << "\n";

    iluminat->actualizeazaValoare(150.0);
    iluminat->actualizeazaValoare(150.0);
    iluminat->actualizeazaValoare(150.0); // in banda de histerezis 80..300 lx
    std::cout << "3. Dupa 3x150 lx -> ramane mod noapte (asteptat DA): "
              << (iluminat->esteModNoapte() ? "DA" : "NU") << "\n";

    iluminat->actualizeazaValoare(400.0);
    iluminat->actualizeazaValoare(400.0);
    iluminat->actualizeazaValoare(400.0); // 3 citiri consecutive > 300 lx
    std::cout << "4. Dupa 3x400 lx -> revine la ZI (mod noapte asteptat NU): "
              << (iluminat->esteModNoapte() ? "DA" : "NU") << "\n";

    iluminat->actualizeazaValoare(60000.0);
    std::cout << "5. La 60000 lx cu MTreg=69 -> saturatie: "
              << (iluminat->esteInSaturatie() ? "DA" : "NU")
              << " (valoare plafonata: " << iluminat->getValoareCurenta() << " lx)\n";

    iluminat->setMtreg(31);
    iluminat->actualizeazaValoare(60000.0);
    std::cout << "6. La 60000 lx cu MTreg=31 -> saturatie: "
              << (iluminat->esteInSaturatie() ? "DA" : "NU")
              << " (limita: " << iluminat->getLimitaSaturatieLux() << " lx)\n";

    std::cout << "\n=== TESTARE SENZOR UV (DFROBOT LTR390 / SEN0540) ===\n";
    std::cout << "1. Conversie raw 11500 la Gain 18x, 20-bit (asteptat 5.0): "
              << SenzorUV::convertesteRawInUVI(11500, SenzorUV::CastigUV::X18, 20) << " UVI\n";
    std::cout << "2. Conversie raw 2875 la Gain 18x, 18-bit (asteptat 5.0): "
              << senzorUV->getValoareCurenta() << " UVI | Risc: "
              << senzorUV->getNivelRiscUV() << "\n";

    iluminat->actualizeazaValoare(30000.0);
    senzorUV->actualizeazaValoare(0.6);
    tempHabitaclu->actualizeazaValoare(36.0);
    std::cout << "3. Raport UV/klx (geam inchis): "
              << senzorUV->calculeazaRaportUVPerKlux(*iluminat) << "\n";
    std::cout << "   " << senzorUV->analizeazaFuziuneSolara(*iluminat, *tempHabitaclu) << "\n";

    senzorUV->actualizeazaValoare(6.5);
    std::cout << "4. Raport UV/klx (geam deschis): "
              << senzorUV->calculeazaRaportUVPerKlux(*iluminat) << "\n";
    std::cout << "   " << senzorUV->analizeazaFuziuneSolara(*iluminat, *tempHabitaclu) << "\n";
    std::cout << "   " << senzorUV->genereazaMesajVocal() << "\n";

    std::cout << "\n=== TESTARE SENZOR AQI (PIMORONI BME680) ===\n";
    std::cout << "1. Categorie initiala (72 IAQ -> Bun): " << senzorAQI->getCategorieIAQ()
              << " | Altitudine estimata: " << senzorAQI->calculeazaAltitudineEstimata() << " m\n";

    senzorAQI->actualizeazaDateComplete(220.0, 0, 1004.0, 45000.0, 950.0, 1.2);
    std::cout << "2. La IAQ 220 cu accuracy 0 -> critica (asteptat NU): "
              << (senzorAQI->esteInStareCritica() ? "DA" : "NU")
              << " | " << senzorAQI->genereazaMesajVocal() << "\n";

    senzorAQI->actualizeazaDateComplete(220.0, 3, 1002.0, 18000.0, 1450.0, 3.8);
    std::cout << "3. La IAQ 220 cu accuracy 3 -> critica (asteptat DA): "
              << (senzorAQI->esteInStareCritica() ? "DA" : "NU")
              << " | " << senzorAQI->genereazaMesajVocal() << "\n";
    std::cout << "4. Variatie presiune: " << senzorAQI->getVariatiePresiuneHpa()
              << " hPa | Scadere brusca (asteptat DA): "
              << (senzorAQI->esteScadereBruscaPresiune() ? "DA" : "NU") << "\n";

    std::cout << "\n=== TESTARE WEATHER API (INTEGRARE METEO & CALIBRARE P0) ===\n";
    WeatherAPI meteo("Bucuresti", 44.4268, 26.1025);

    const bool okParse = meteo.parseazaRaspunsSimplificat(
        "temp=22.0;hum=45;p0=1011.0;wind=12;uv=7.0;aqi=42;cond=SENIN");
    std::cout << "1. Parse valid (asteptat DA): " << (okParse ? "DA" : "NU") << "\n";
    meteo.afiseazaStare();
    std::cout << "   Altitudine calibrata cu P0 meteo: "
              << meteo.calculeazaAltitudineCalibrata(*senzorAQI) << " m\n";
    std::cout << "   Diferenta T_int - T_ext: "
              << meteo.calculeazaDiferentaTemperatura(*tempHabitaclu) << " C\n";
    std::cout << "   Recomandare aerisire (IAQ intern 220 vs extern 42, asteptat DA): "
              << (meteo.recomandaAerisire(*senzorAQI) ? "DA" : "NU") << "\n";
    std::cout << "   " << meteo.recomandaVentilatie(*senzorAQI) << "\n";

    senzorUV->actualizeazaValoare(0.6);
    std::cout << "2. " << meteo.valideazaUVCuExterior(*senzorUV) << "\n";

    meteo.actualizeazaDateMeteo(1.5, 90.0, 1018.0, 8.0, 0.5, 190.0, WeatherAPI::StareMeteo::CEATA, 60);
    std::cout << "3. Risc polei (asteptat DA): " << (meteo.esteRiscPolei() ? "DA" : "NU") << "\n";
    std::cout << "   " << meteo.recomandaVentilatie(*senzorAQI) << "\n";
    std::cout << "   " << meteo.genereazaAvertizareMeteo(*tempHabitaclu, *umidHabitaclu, *senzorAQI) << "\n";

    meteo.actualizeazaVechimeDate(2000);
    std::cout << "4. Cache expirat -> P0 referinta (asteptat 1013.25): "
              << meteo.getPresiuneReferintaHpa() << " hPa\n";

    const bool badParse = meteo.parseazaRaspunsSimplificat("temp=999;hum=abc");
    std::cout << "5. Parse invalid (asteptat NU): " << (badParse ? "DA" : "NU")
              << " | Motiv: " << meteo.getUltimaEroare() << "\n";

    std::cout << "\n=== TESTARE FUZIUNE DINAMICA & STARE ===\n";

    gps->actualizeazaDateGPS(45.0, 44.4275, 26.1030);
    imu->actualizeazaDateComplete(0.18, -0.65, 3.0);
    std::cout << "1. GPS + IMU (Franare): " << gps->analizeazaFuziuneDinamica(*imu) << "\n";

    gps->actualizeazaDateGPS(45.0, 44.4280, 26.1035);
    imu->actualizeazaDateComplete(0.25, -0.60, 6.0);
    std::cout << "2. GPS + IMU (Groapa):  " << gps->analizeazaFuziuneDinamica(*imu) << "\n";

    gps->actualizeazaDateGPS(55.0, 44.4290, 26.1045);
    imu->actualizeazaDateComplete(0.34, -0.05, 5.0);
    std::cout << "3. GPS + IMU (Uzura):   " << gps->analizeazaFuziuneDinamica(*imu) << "\n";
    std::cout << "4. RTC + IMU (Istoric): " << rtc->analizeazaImbatranireComponente(*imu) << "\n";

    std::cout << "\n=== TESTARE MEMORIE SD (CARD SPI / FAT32) ===\n";
    MemorieSD cardSD("LOG", 5, 600ULL, MemorieSD::CAPACITATE_MAX_FAT32_BYTES, true);

    std::cout << "1. Snapshot 1 scris: " << (cardSD.inregistreazaSnapshotCSV(*rtc, senzori) ? "DA" : "NU")
              << " | Ramase in buffer (asteptat 4): " << cardSD.getDimensiuneBuffer() << "\n";

    rtc->actualizeazaTimpSiUzura("2026-12-03", "10:39:03", 240.0);
    std::cout << "2. Snapshot 2 scris: " << (cardSD.inregistreazaSnapshotCSV(*rtc, senzori) ? "DA" : "NU")
              << " | Fisier activ: " << cardSD.getNumeFisierCurent()
              << " (index " << cardSD.getIndexFisier() << ")\n";

    std::cout << "3. Safe shutdown (flush + demontare): "
              << (cardSD.pregatesteSafeShutdown() ? "DA" : "NU") << "\n";
    cardSD.afiseazaStare();

    std::cout << "4. Scriere dupa demontare (asteptat NU): "
              << (cardSD.inregistreazaSnapshotCSV(*rtc, senzori) ? "DA" : "NU")
              << " | Motiv: " << cardSD.getUltimaEroare() << "\n";

    MemorieSD cardPlin("TST", 2, 1024ULL, 120ULL, false);
    std::cout << "5. Test card plin (asteptat NU): "
              << (cardPlin.inregistreazaSnapshotCSV(*rtc, senzori) ? "DA" : "NU")
              << " | Motiv: " << cardPlin.getUltimaEroare() << "\n";
    cardPlin.pregatesteSafeShutdown();

    std::cout << "\n=== TESTARE UNITATE CENTRALA (ORCHESTRARE, UART & COOLDOWN TTS) ===\n";
    UnitateCentrala unitate("SDM Auto Assistant", 10.0);
    unitate.conecteazaSenzori(
        tempHabitaclu.get(), umidHabitaclu.get(), imu.get(), micFFT.get(),
        gps.get(), rtc.get(), iluminat.get(), senzorUV.get(), senzorAQI.get()
    );
    unitate.getWeatherAPI().parseazaRaspunsSimplificat(
        "temp=22.0;hum=45;p0=1011.0;wind=12;uv=7.0;aqi=42;cond=SENIN");

    bool emisTTS = false;
    UnitateCentrala::Alerta alerta = unitate.executaCiclu(0.0, emisTTS, true);
    std::cout << "1. t=0s [" << UnitateCentrala::prioritateToString(alerta.prioritate)
              << " - " << alerta.sursa << "] TTS (asteptat DA): " << (emisTTS ? "DA" : "NU") << "\n";

    alerta = unitate.executaCiclu(4.0, emisTTS, true);
    std::cout << "2. t=4s [" << UnitateCentrala::prioritateToString(alerta.prioritate)
              << " - " << alerta.sursa << "] TTS suprimat (asteptat NU): " << (emisTTS ? "DA" : "NU") << "\n";

    unitate.getWeatherAPI().parseazaRaspunsSimplificat(
        "temp=1.0;hum=92;p0=1018.0;wind=10;uv=0.2;aqi=190;cond=CEATA");
    alerta = unitate.executaCiclu(6.0, emisTTS, true);
    std::cout << "3. t=6s [" << UnitateCentrala::prioritateToString(alerta.prioritate)
              << " - " << alerta.sursa << "] Preemptiune HIGH (asteptat DA): " << (emisTTS ? "DA" : "NU") << "\n";

    alerta = unitate.executaCiclu(10.0, emisTTS, false);
    std::cout << "4. t=10s [" << UnitateCentrala::prioritateToString(alerta.prioritate)
              << "] acelasi HIGH in cooldown (asteptat NU): " << (emisTTS ? "DA" : "NU") << "\n";

    alerta = unitate.executaCiclu(17.0, emisTTS, false);
    std::cout << "5. t=17s [" << UnitateCentrala::prioritateToString(alerta.prioritate)
              << "] dupa expirarea cooldown (asteptat DA): " << (emisTTS ? "DA" : "NU") << "\n";

    const std::string pachetUART = unitate.genereazaPachetUART();
    std::string pachetCorupt = pachetUART;
    pachetCorupt[1] = 'X';
    std::cout << "6. UART: " << pachetUART << "\n";
    std::cout << "   Checksum valid (asteptat DA): "
              << (UnitateCentrala::valideazaChecksumUART(pachetUART) ? "DA" : "NU")
              << " | Pachet corupt (asteptat NU): "
              << (UnitateCentrala::valideazaChecksumUART(pachetCorupt) ? "DA" : "NU") << "\n";

    unitate.afiseazaPanouUI();
    std::cout << "7. Safe shutdown sistem (asteptat DA): "
              << (unitate.opresteInSiguranta() ? "DA" : "NU") << "\n";
    unitate.getMemorieSD().afiseazaStare();

    alerta = unitate.executaCiclu(20.0, emisTTS, false);
    std::cout << "8. Dupa oprire -> TTS (asteptat NU): " << (emisTTS ? "DA" : "NU")
              << " | Mesaj: " << alerta.mesaj << "\n";

    std::cout << "\n=== TESTARE ETAPA 1: TEMPLATE BufferCircular<T> & EXCEPTII ===\n";

    BufferCircular<double> istoricTemp(3);
    istoricTemp += 20.0;
    istoricTemp += 22.0;
    istoricTemp += 24.0;
    istoricTemp.adauga(26.0);
    std::cout << "1. BufferCircular<double>: " << istoricTemp
              << " | Media (asteptat 24): " << istoricTemp.calculeazaMedia() << " C\n";

    BufferCircular<UnitateCentrala::Alerta> istoricAlerte(2);
    istoricAlerte.adauga({UnitateCentrala::PrioritateAlerta::LOW, "Iluminat", "Mod noapte activat."});
    istoricAlerte.adauga({UnitateCentrala::PrioritateAlerta::MEDIUM, "Microclimat", "Risc condens."});
    istoricAlerte.adauga({UnitateCentrala::PrioritateAlerta::HIGH, "WeatherAPI", "Risc polei."});
    std::cout << "2. BufferCircular<Alerta> dim (asteptat 2): " << istoricAlerte.getDimensiune()
              << " | Continut: " << istoricAlerte << "\n";

    EroareSistemAuto::reseteazaContorExceptii();

    try {
        proceseazaTelemetrieStrict(meteo, "temp=999;hum=abc", pachetUART);
    } catch (const EroareSistemAuto& ex) {
        std::cout << "3. Prinsa ca baza (upcast): " << ex.what() << "\n";
    }

    try {
        proceseazaTelemetrieStrict(meteo,
                                   "temp=12.0;hum=60;p0=1013.2;wind=5;uv=1;aqi=30;cond=SENIN",
                                   pachetCorupt);
    } catch (const EroareSistemAuto& ex) {
        std::cout << "4. Prinsa ca baza (upcast): " << ex.what() << "\n";
    }

    try {
        verificaScriereSDStrict(cardSD, *rtc, senzori);
    } catch (const EroareStocareSD& ex) {
        std::cout << "5. Prinsa specific SD: " << ex.what() << "\n";
    } catch (const EroareSistemAuto& ex) {
        std::cout << "5. Prinsa ca baza: " << ex.what() << "\n";
    }

    try {
        std::cout << istoricTemp[99] << "\n";
    } catch (const std::exception& ex) {
        std::cout << "6. Prinsa ca std::exception: " << ex.what() << "\n";
    }

    std::cout << "7. Total exceptii contorizate static (asteptat 4): "
              << EroareSistemAuto::getNumarTotalExceptii() << "\n";

    std::cout << "\n=== TESTARE ETAPA 2: OPERATORI, DOWNCAST & STL CU LAMBDA ===\n";

    // 1. Constructori supraincarcati WeatherAPI (default + 4 parametri cu payload)
    WeatherAPI meteoDefault;
    WeatherAPI meteoB("Bucuresti", 44.4268, 26.1025,
                      "temp=18.5;hum=55;p0=1015.0;wind=10;uv=4.0;aqi=35;cond=INNORAT");
    std::istringstream issMeteo("temp=18.5;hum=55;p0=1015.0;wind=10;uv=4.0;aqi=35;cond=INNORAT");
    issMeteo >> meteoDefault;
    std::cout << "1. operator>> valid (asteptat DA): " << (!issMeteo.fail() ? "DA" : "NU")
              << " | operator== (asteptat DA): " << (meteoDefault == meteoB ? "DA" : "NU") << "\n";
    std::cout << "   operator<<: " << meteoDefault << "\n";

    meteoDefault += 2000; // operator+= membru: depaseste cache-ul de 1800 s
    std::cout << "2. Dupa meteoDefault += 2000 -> proaspete (asteptat NU): "
              << (meteoDefault.suntDateValideSiProaspete() ? "DA" : "NU")
              << " | inca == ca date (asteptat DA): " << (meteoDefault == meteoB ? "DA" : "NU") << "\n";

    try {
        WeatherAPI meteoInvalid("Buzau", 45.15, 26.82, "temp=invalid;hum=50;p0=1013");
        std::cout << meteoInvalid << "\n";
    } catch (const EroareValidareDate& ex) {
        std::cout << "3. Ctor 4-arg payload invalid prins: " << ex.what() << "\n";
    }

    // 2. Downcast (dynamic_cast) pe senzorii din UnitateCentrala
    iluminat->setMtreg(69);
    iluminat->actualizeazaValoare(60000.0); // saturatie la MTreg=69
    senzorUV->setModCanal(SenzorUV::ModCanal::ALS);
    senzorUV->actualizeazaValoare(9.0);     // UV foarte ridicat -> trebuie comutat pe Gain X3
    const int optimizati = unitate.optimizeazaSenzoriOpticiPentruSoare();
    std::cout << "4. Downcast optimizeazaSenzoriOptici (asteptat 2): " << optimizati
              << " | Limita BH1750: " << iluminat->getLimitaSaturatieLux()
              << " lx | Gain UV: " << static_cast<int>(senzorUV->getCastig()) << "x\n";

    std::cout << "5. Downcast scor risc ambiental: "
              << unitate.calculeazaScorRiscAmbiental() << "/100\n";

    const std::vector<std::string> recomandari = unitate.genereazaRecomandariCalibrare();
    std::cout << "6. Downcast recomandari calibrare (" << recomandari.size() << "):\n";
    for (const std::string& rec : recomandari) {
        std::cout << "   - " << rec << "\n";
    }

    // 3. Algoritmi STL cu lambda + map + BufferCircular<Alerta>
    std::cout << "7. Alerte cu prioritate >= MEDIUM (count_if lambda): "
              << unitate.numaraAlerteCelPutin(UnitateCentrala::PrioritateAlerta::MEDIUM) << "\n";
    const std::vector<Senzor*> senzorCritici = unitate.getSenzoriCritici();
    std::cout << "8. Senzori critici (copy_if lambda): " << senzorCritici.size() << " -> ";
    for (std::size_t i = 0; i < senzorCritici.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << senzorCritici[i]->getNume();
    }
    std::cout << "\n";

    unitate.afiseazaStatisticiAlerte();
    std::cout << "9. Ultimele alerte TTS (BufferCircular dim="
              << unitate.getIstoricAlerteTTS().getDimensiune() << ")\n\n";

    return 0;
}