#ifndef DESIGN_PATTERNS_H
#define DESIGN_PATTERNS_H

#include <cstddef>
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

enum class PrioritateAlerta {
    INFO = 0,
    LOW = 1,     // confort, faruri/tunel, mentenanta RTC+IMU
    MEDIUM = 2,  // risc condens, poluare moderata, uzura suspensie, UV/efect de sera, zgomot FFT
    HIGH = 3     // siguranta critica: polei, furtuna/ceata, franare brusca, IAQ sever/extrem
};

struct Alerta {
    PrioritateAlerta prioritate = PrioritateAlerta::INFO;
    std::string sursa;
    std::string mesaj;
};

std::string prioritateToString(PrioritateAlerta prioritate);
std::ostream& operator<<(std::ostream& os, const Alerta& alerta);

// ==================== DESIGN PATTERN 1: OBSERVER ====================

class IObservatorAlerta {
public:
    virtual ~IObservatorAlerta();
    virtual void laAlertaEmisa(const Alerta& alerta, double timpSec) = 0;
};

class ObservatorConsolaTTS : public IObservatorAlerta {
private:
    bool activ;

public:
    explicit ObservatorConsolaTTS(bool activ_ = true);
    ~ObservatorConsolaTTS() override;

    void laAlertaEmisa(const Alerta& alerta, double timpSec) override;
    void setActiv(bool activ_) noexcept;
    bool getActiv() const noexcept;
};

class ObservatorStatistici : public IObservatorAlerta {
private:
    std::size_t totalNotificari;
    std::map<PrioritateAlerta, int> contorPePrioritate;
    double timpUltimaNotificareSec;
    std::string ultimaSursa;

public:
    ObservatorStatistici();
    ~ObservatorStatistici() override;

    void laAlertaEmisa(const Alerta& alerta, double timpSec) override;
    void reseteaza();
    void afiseazaRezumat() const;

    std::size_t getTotalNotificari() const noexcept;
    int getNumarPentruPrioritate(PrioritateAlerta prioritate) const;
    double getTimpUltimaNotificareSec() const noexcept;
    const std::string& getUltimaSursa() const noexcept;
};

// ==================== DESIGN PATTERN 2: STRATEGY ====================

class IStrategiePrioritizare {
public:
    virtual ~IStrategiePrioritizare();

    virtual std::string getNume() const = 0;
    virtual int calculeazaScorPrioritate(const Alerta& alerta) const = 0;
    virtual std::unique_ptr<IStrategiePrioritizare> cloneaza() const = 0;

    void sorteaza(std::vector<Alerta>& alerte) const;
};

class StrategieSiguranta : public IStrategiePrioritizare {
public:
    ~StrategieSiguranta() override;

    std::string getNume() const override;
    int calculeazaScorPrioritate(const Alerta& alerta) const override;
    std::unique_ptr<IStrategiePrioritizare> cloneaza() const override;
};

class StrategieConfort : public IStrategiePrioritizare {
public:
    ~StrategieConfort() override;

    std::string getNume() const override;
    int calculeazaScorPrioritate(const Alerta& alerta) const override;
    std::unique_ptr<IStrategiePrioritizare> cloneaza() const override;
};

#endif