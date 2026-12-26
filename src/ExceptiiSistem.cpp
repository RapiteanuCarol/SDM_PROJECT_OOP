#include "ExceptiiSistem.h"

#include <sstream>

std::size_t EroareSistemAuto::numarTotalExceptii = 0;

EroareSistemAuto::EroareSistemAuto(const std::string& modul_,
                                   const std::string& mesaj_,
                                   int codEroare_)
    : modul(modul_.empty() ? "Sistem" : modul_),
      mesajDetaliat(mesaj_),
      codEroare(codEroare_),
      mesajComplet(formateazaMesaj(modul, codEroare, mesajDetaliat)) {
    ++numarTotalExceptii;
}

const char* EroareSistemAuto::what() const noexcept {
    return mesajComplet.c_str();
}

const std::string& EroareSistemAuto::getModul() const noexcept {
    return modul;
}

const std::string& EroareSistemAuto::getMesajDetaliat() const noexcept {
    return mesajDetaliat;
}

int EroareSistemAuto::getCodEroare() const noexcept {
    return codEroare;
}

std::string EroareSistemAuto::formateazaMesaj(const std::string& modul_,
                                              int cod_,
                                              const std::string& mesaj_) {
    std::ostringstream oss;
    oss << "[Eroare #" << cod_ << " | " << modul_ << "] " << mesaj_;
    return oss.str();
}

std::size_t EroareSistemAuto::getNumarTotalExceptii() noexcept {
    return numarTotalExceptii;
}

void EroareSistemAuto::reseteazaContorExceptii() noexcept {
    numarTotalExceptii = 0;
}

EroareValidareDate::EroareValidareDate(const std::string& mesaj_,
                                       const std::string& modul_,
                                       int codEroare_)
    : EroareSistemAuto(modul_, mesaj_, codEroare_) {}

EroareStocareSD::EroareStocareSD(const std::string& mesaj_,
                                 int codEroare_)
    : EroareSistemAuto("MemorieSD", mesaj_, codEroare_) {}

EroareProtocolUART::EroareProtocolUART(const std::string& mesaj_,
                                       int codEroare_)
    : EroareSistemAuto("ProtocolUART", mesaj_, codEroare_) {}