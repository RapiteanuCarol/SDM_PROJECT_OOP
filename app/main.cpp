#include <iostream>
#include <array>
#include <iostream>
#include "SenzorTemperatura.h"
#include "SenzorUmiditate.h"


int main() {
    SenzorTemperatura tempHabitaclu(1, "Temperatura Habitaclu", 35.0);
    SenzorUmiditate umidHabitaclu(2, "Umiditate Habitaclu", 75.0);

    // Simulam un scenariu real: 20°C in habitaclu si 85% umiditate (ploaie afara)
    tempHabitaclu.actualizeazaValoare(20.0);
    umidHabitaclu.actualizeazaValoare(85.0);

    tempHabitaclu.afiseazaStare();
    umidHabitaclu.afiseazaStare();

    std::cout << "Punct de roua calculat: "
              << umidHabitaclu.getPunctDeRouaCurent(tempHabitaclu) << " °C\n";
    std::cout << umidHabitaclu.genereazaSfatMicroclimat(tempHabitaclu) << "\n\n";

    return 0;
}
