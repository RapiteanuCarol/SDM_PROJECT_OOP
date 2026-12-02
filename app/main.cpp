#include <iostream>
#include <vector>
#include "SenzorTemperatura.h"
#include "SenzorUmiditate.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"

int main() {
    auto* tempHabitaclu = new SenzorTemperatura(1, "Temperatura Habitaclu", 35.0);
    auto* umidHabitaclu = new SenzorUmiditate(2, "Umiditate Habitaclu", 75.0);
    auto* imu = new SenzorIMU(3, "Unitate Inertiala (IMU)", 0.30);
    auto* micFFT = new SenzorPresiuneSonora(4, "Microfon FFT", 80.0);

    // 1. Simulare Microclimat (T&H)
    tempHabitaclu->actualizeazaValoare(20.0);
    umidHabitaclu->actualizeazaValoare(85.0);

    // 2. Simulare Dinamica & Stare - Scenariul A: Muzica tare (85 dB, 120 Hz), fara vibratii
    imu->actualizeazaDateComplete(0.08, 0.05, 5.0);
    micFFT->actualizeazaSpectruFFT(85.0, 120.0);

    std::cout << "=== STARE CURENTA SENZORI (POLIMORFISM) ===\n";
    std::vector<Senzor*> senzori = {tempHabitaclu, umidHabitaclu, imu, micFFT};
    for (const Senzor* s : senzori) {
        s->afiseazaStare();
    }

    std::cout << "\n=== REZULTATE FUZIUNE SENZORI ===\n";
    std::cout << "1. Microclimat: " << umidHabitaclu->genereazaSfatMicroclimat(*tempHabitaclu) << "\n";
    std::cout << "2. Vibro-Acustic (Scenariu A): " << micFFT->analizeazaFuziuneVibroAcustica(*imu) << "\n";

    // Scenariul B: Vibratii ridicate (0.42 g) + frecventa acuta (1850 Hz) -> uzura mecanica
    imu->actualizeazaDateComplete(0.42, -0.10, 8.0);
    micFFT->actualizeazaSpectruFFT(83.0, 1850.0);
    std::cout << "3. Vibro-Acustic (Scenariu B): " << micFFT->analizeazaFuziuneVibroAcustica(*imu) << "\n\n";

    for (Senzor* s : senzori) {
        delete s;
    }

    return 0;
}