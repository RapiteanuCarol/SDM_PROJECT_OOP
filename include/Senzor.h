#ifndef SENZOR_H
#define SENZOR_H

#include <iostream>
#include <string>

class Senzor {
protected:
    int id;
    std::string nume;
    std::string unitateMasura;
    double valoareCurenta;
    double pragCritic;
    int timpRaspunsMs;
    bool esteActiv;

public:
    Senzor();
    Senzor(int id_, const std::string& nume_, const std::string& unitate_, double pragCritic_, int timpRaspunsMs_);
    Senzor(const Senzor& other);
    Senzor& operator=(const Senzor& other);
    virtual ~Senzor();

    int getId() const;
    const std::string& getNume() const;
    const std::string& getUnitateMasura() const;
    double getValoareCurenta() const;
    double getPragCritic() const;
    int getTimpRaspunsMs() const;
    bool getEsteActiv() const;
    void setActiv(bool status);
    void setPragCritic(double pragNou);

    virtual void actualizeazaValoare(double valoareNoua) = 0;
    virtual bool esteInStareCritica() const = 0;
    virtual std::string genereazaMesajVocal() const = 0;

    virtual void afiseazaStare() const;
};

#endif