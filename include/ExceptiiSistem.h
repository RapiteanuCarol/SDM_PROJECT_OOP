#ifndef EXCEPTII_SISTEM_H
#define EXCEPTII_SISTEM_H

#include <cstddef>
#include <exception>
#include <string>

class EroareSistemAuto : public std::exception {
private:
    std::string modul;
    std::string mesajDetaliat;
    int codEroare;
    std::string mesajComplet;

    // Atribut static non-trivial: contorizeaza toate erorile diagnosticate in sesiune
    static std::size_t numarTotalExceptii;

public:
    EroareSistemAuto(const std::string& modul_,
                     const std::string& mesaj_,
                     int codEroare_ = 0);
    EroareSistemAuto(const EroareSistemAuto&) = default;
    EroareSistemAuto& operator=(const EroareSistemAuto&) = default;
    EroareSistemAuto(EroareSistemAuto&&) noexcept = default;
    EroareSistemAuto& operator=(EroareSistemAuto&&) noexcept = default;
    ~EroareSistemAuto() noexcept override = default;

    const char* what() const noexcept override;

    const std::string& getModul() const noexcept;
    const std::string& getMesajDetaliat() const noexcept;
    int getCodEroare() const noexcept;

    // Functii statice non-triviale pentru diagnostic
    static std::string formateazaMesaj(const std::string& modul_,
                                       int cod_,
                                       const std::string& mesaj_);
    static std::size_t getNumarTotalExceptii() noexcept;
    static void reseteazaContorExceptii() noexcept;
};

class EroareValidareDate : public EroareSistemAuto {
public:
    explicit EroareValidareDate(const std::string& mesaj_,
                                const std::string& modul_ = "ValidareDate",
                                int codEroare_ = 100);
};

class EroareStocareSD : public EroareSistemAuto {
public:
    explicit EroareStocareSD(const std::string& mesaj_,
                             int codEroare_ = 200);
};

class EroareProtocolUART : public EroareSistemAuto {
public:
    explicit EroareProtocolUART(const std::string& mesaj_,
                                int codEroare_ = 300);
};

#endif