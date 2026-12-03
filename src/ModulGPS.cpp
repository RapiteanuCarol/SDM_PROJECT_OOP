#include "ModulGPS.h"

ModulGPS::ModulGPS(int id_, const std::string& nume_, double pragVitezaExcesivaKmh_,
                   double pragVitezaCroazieraKmh_, int timpRaspunsMs_)
    : Senzor(id_, nume_, "km/h", pragVitezaExcesivaKmh_, timpRaspunsMs_),
      latitudine(44.4268),
      longitudine(26.1025),
      vitezaAnterioara(0.0),
      pragVitezaCroaziera(pragVitezaCroazieraKmh_) {}

ModulGPS::ModulGPS(const ModulGPS& other)
    : Senzor(other),
      latitudine(other.latitudine),
      longitudine(other.longitudine),
      vitezaAnterioara(other.vitezaAnterioara),
      pragVitezaCroaziera(other.pragVitezaCroaziera) {}

ModulGPS& ModulGPS::operator=(const ModulGPS& other) {
    if (this != &other) {
        Senzor::operator=(other);
        latitudine = other.latitudine;
        longitudine = other.longitudine;
        vitezaAnterioara = other.vitezaAnterioara;
        pragVitezaCroaziera = other.pragVitezaCroaziera;
    }
    return *this;
}

ModulGPS::~ModulGPS() {
    std::cout << "[LOG] Destructor ModulGPS apelat.\n";
}

void ModulGPS::actualizeazaValoare(double valoareNoua) {
    vitezaAnterioara = valoareCurenta;
    valoareCurenta = valoareNoua;
}

void ModulGPS::actualizeazaDateGPS(double vitezaKmh, double lat, double lon) {
    vitezaAnterioara = valoareCurenta;
    valoareCurenta = vitezaKmh;
    latitudine = lat;
    longitudine = lon;
}

bool ModulGPS::esteInStareCritica() const {
    if (!esteActiv) {
        return false;
    }
    return valoareCurenta >= pragCritic;
}

std::string ModulGPS::genereazaMesajVocal() const {
    if (!esteInStareCritica()) {
        return "Viteza de deplasare este in limitele configurate.";
    }

    return "ATENTIE VOCAL (GPS): Viteza excesiva detectata (" +
           std::to_string(static_cast<int>(valoareCurenta)) +
           " km/h). Adapteaza viteza la conditiile de drum.";
}

double ModulGPS::getLatitudine() const {
    return latitudine;
}

double ModulGPS::getLongitudine() const {
    return longitudine;
}

double ModulGPS::getVariatieViteza() const {
    return valoareCurenta - vitezaAnterioara;
}

double ModulGPS::getPragVitezaCroaziera() const {
    return pragVitezaCroaziera;
}

std::string ModulGPS::analizeazaFuziuneDinamica(const SenzorIMU& imu) const {
    const double accelLong = imu.getAcceleratieLongitudinala();
    const double deltaViteza = getVariatieViteza();

    
    if (accelLong <= -0.55 && deltaViteza <= -15.0) {
        return "ATENTIE VOCAL (Fuziune GPS + IMU): Franare brusca confirmata (scadere cu " +
               std::to_string(static_cast<int>(-deltaViteza)) +
               " km/h)! Incearca sa anticipezi traficul si sa pastrezi o distanta de siguranta mai mare.";
    }

    if (accelLong <= -0.55 && deltaViteza > -15.0) {
        return "INFO (Fuziune GPS + IMU): Soc detectat pe accelerometru fara scadere reala de viteza (posibila groapa/denivelare).";
    }

    if (valoareCurenta >= pragVitezaCroaziera && imu.esteInStareCritica()) {
        return "ATENTIE VOCAL (Fuziune GPS + IMU): Vibratii neobisnuite la viteza de croaziera (" +
               std::to_string(static_cast<int>(valoareCurenta)) +
               " km/h). Posibila uzura la suspensie sau roti neechilibrate.";
    }

    if (esteInStareCritica()) {
        return genereazaMesajVocal();
    }

    return "Dinamica vehiculului si viteza sunt in parametri normali.";
}