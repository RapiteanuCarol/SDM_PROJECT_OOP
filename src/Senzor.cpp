#include "Senzor.h"
#include <cmath>

Senzor::Senzor()
    : id(0),
      nume("Necunoscut"),
      unitateMasura("-"),
      valoareCurenta(0.0),
      pragCritic(0.0),
      timpRaspunsMs(1000),
      esteActiv(true) {}

Senzor::Senzor(int id_,
               const std::string& nume_,
               const std::string& unitate_,
               double pragCritic_,
               int timpRaspunsMs_)
    : id(id_),
      nume(nume_),
      unitateMasura(unitate_),
      valoareCurenta(0.0),
      pragCritic(pragCritic_),
      timpRaspunsMs(timpRaspunsMs_),
      esteActiv(true) {}

Senzor::Senzor(const Senzor& other)
    : id(other.id),
      nume(other.nume),
      unitateMasura(other.unitateMasura),
      valoareCurenta(other.valoareCurenta),
      pragCritic(other.pragCritic),
      timpRaspunsMs(other.timpRaspunsMs),
      esteActiv(other.esteActiv) {}

Senzor& Senzor::operator=(const Senzor& other) {
    if (this != &other) {
        id = other.id;
        nume = other.nume;
        unitateMasura = other.unitateMasura;
        valoareCurenta = other.valoareCurenta;
        pragCritic = other.pragCritic;
        timpRaspunsMs = other.timpRaspunsMs;
        esteActiv = other.esteActiv;
    }
    return *this;
}

Senzor::~Senzor() {
    std::cout << "[LOG] Destructor Senzor: " << nume << " (ID: " << id << ") eliberat.\n";
}

int Senzor::getId() const { return id; }
const std::string& Senzor::getNume() const { return nume; }
const std::string& Senzor::getUnitateMasura() const { return unitateMasura; }
double Senzor::getValoareCurenta() const { return valoareCurenta; }
double Senzor::getPragCritic() const { return pragCritic; }
int Senzor::getTimpRaspunsMs() const { return timpRaspunsMs; }
bool Senzor::getEsteActiv() const { return esteActiv; }
void Senzor::setActiv(bool status) { esteActiv = status; }

void Senzor::setPragCritic(double pragNou) {
    if (std::isfinite(pragNou)) {
        pragCritic = pragNou;
    }
}

void Senzor::afiseazaStare() const {
    std::cout << "[" << nume << "] Valoare: " << valoareCurenta << " " << unitateMasura
              << " | Prag: " << pragCritic << " " << unitateMasura
              << " | Esantionare: " << timpRaspunsMs << " ms\n";
}