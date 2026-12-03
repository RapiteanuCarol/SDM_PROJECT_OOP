#include <iostream>
#include <vector>
#include "SenzorTemperatura.h"
#include "SenzorUmiditate.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"
#include "ModulGPS.h"
#include "ModulRTC.h"

int main() {
    auto* tempHabitaclu = new SenzorTemperatura(1, "Temperatura Habitaclu", 35.0);
    auto* umidHabitaclu = new SenzorUmiditate(2, "Umiditate Habitaclu", 75.0);
    auto* imu = new SenzorIMU(3, "Unitate Inertiala (IMU)", 0.30);
    auto* micFFT = new SenzorPresiuneSonora(4, "Microfon FFT", 80.0);
    auto* gps = new ModulGPS(5, "Modul GPS", 130.0, 50.0);
    auto* rtc = new ModulRTC(6, "Modul RTC", 365.0, 0.08);

    // Initializare valori de baza
    tempHabitaclu->actualizeazaValoare(20.0);
    umidHabitaclu->actualizeazaValoare(85.0);
    imu->actualizeazaDateComplete(0.10, 0.02, 4.0);
    micFFT->actualizeazaSpectruFFT(62.0, 250.0);
    gps->actualizeazaDateGPS(65.0, 44.4268, 26.1025);
    rtc->actualizeazaTimpSiUzura("2026-12-03", "10:39:00", 240.0);

    std::cout << "=== STARE CURENTA SENZORI (POLIMORFISM) ===\n";
    std::vector<Senzor*> senzori = {tempHabitaclu, umidHabitaclu, imu, micFFT, gps, rtc};
    for (const Senzor* s : senzori) {
        s->afiseazaStare();
    }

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