#include <iostream>
#include <vector>
#include "SenzorTemperatura.h"
#include "SenzorUmiditate.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"
#include "ModulGPS.h"
#include "ModulRTC.h"
#include "SenzorIluminat.h"
#include "SenzorUV.h"

int main() {
    auto* tempHabitaclu = new SenzorTemperatura(1, "Temperatura Habitaclu", 35.0);
    auto* umidHabitaclu = new SenzorUmiditate(2, "Umiditate Habitaclu", 75.0);
    auto* imu = new SenzorIMU(3, "Unitate Inertiala (IMU)", 0.30);
    auto* micFFT = new SenzorPresiuneSonora(4, "Microfon FFT", 80.0);
    auto* gps = new ModulGPS(5, "Modul GPS", 130.0, 50.0);
    auto* rtc = new ModulRTC(6, "Modul RTC", 365.0, 0.08);
    auto* iluminat = new SenzorIluminat(7, "Iluminat Bord", 80.0, 300.0, 3);
    auto* senzorUV = new SenzorUV(8, "Senzor UV (LTR390)", 6.0);

    tempHabitaclu->actualizeazaValoare(20.0);
    umidHabitaclu->actualizeazaValoare(85.0);
    imu->actualizeazaDateComplete(0.10, 0.02, 4.0);
    micFFT->actualizeazaSpectruFFT(62.0, 250.0);
    gps->actualizeazaDateGPS(65.0, 44.4268, 26.1025);
    rtc->actualizeazaTimpSiUzura("2026-12-03", "10:39:00", 240.0);
    iluminat->actualizeazaValoare(450.0);
    senzorUV->actualizeazaDateUV(2875); // la Gain 18x, 18-bit (575 counts/UVI) -> 5.0 UVI

    std::cout << "=== STARE CURENTA SENZORI (POLIMORFISM) ===\n";
    std::vector<Senzor*> senzori = {
        tempHabitaclu, umidHabitaclu, imu, micFFT, gps, rtc, iluminat, senzorUV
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

    // Scenariul A: soare puternic (30000 lx), geam inchis (UV filtrat = 0.6 UVI), cabina incinsa (36 C)
    iluminat->actualizeazaValoare(30000.0);
    senzorUV->actualizeazaValoare(0.6);
    tempHabitaclu->actualizeazaValoare(36.0);
    std::cout << "3. Raport UV/klx (geam inchis): "
              << senzorUV->calculeazaRaportUVPerKlux(*iluminat) << "\n";
    std::cout << "   " << senzorUV->analizeazaFuziuneSolara(*iluminat, *tempHabitaclu) << "\n";

    // Scenariul B: aceeasi lumina (30000 lx), dar geam deschis (UV sare la 6.5 UVI)
    senzorUV->actualizeazaValoare(6.5);
    std::cout << "4. Raport UV/klx (geam deschis): "
              << senzorUV->calculeazaRaportUVPerKlux(*iluminat) << "\n";
    std::cout << "   " << senzorUV->analizeazaFuziuneSolara(*iluminat, *tempHabitaclu) << "\n";
    std::cout << "   " << senzorUV->genereazaMesajVocal() << "\n";

    std::cout << "\n=== TESTARE FUZIUNE DINAMICA & STARE ===\n";

    // Scenariul 1: Franare brusca reala (viteza scade de la 65 la 45 km/h + deceleratie -0.65g)
    gps->actualizeazaDateGPS(45.0, 44.4275, 26.1030);
    imu->actualizeazaDateComplete(0.18, -0.65, 3.0);
    std::cout << "1. GPS + IMU (Franare): " << gps->analizeazaFuziuneDinamica(*imu) << "\n";

    // Scenariul 2: Groapa pe drum (deceleratie scurta -0.60g, dar viteza ramane constanta 45 km/h)
    gps->actualizeazaDateGPS(45.0, 44.4280, 26.1035);
    imu->actualizeazaDateComplete(0.25, -0.60, 6.0);
    std::cout << "2. GPS + IMU (Groapa):  " << gps->analizeazaFuziuneDinamica(*imu) << "\n";

    // Scenariul 3: Uzura mecanica in timp (viteza croaziera 55 km/h + vibratii 0.34g + 240 zile de la revizie)
    gps->actualizeazaDateGPS(55.0, 44.4290, 26.1045);
    imu->actualizeazaDateComplete(0.34, -0.05, 5.0);
    std::cout << "3. GPS + IMU (Uzura):   " << gps->analizeazaFuziuneDinamica(*imu) << "\n";
    std::cout << "4. RTC + IMU (Istoric): " << rtc->analizeazaImbatranireComponente(*imu) << "\n\n";

    for (Senzor* s : senzori) {
        delete s;
    }

    return 0;
}