#include "MemorieSD.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>

namespace {
constexpr std::string_view ANTET_CSV = "timestamp,id,nume,valoare,unitate,prag_critic,critic";

std::uint64_t dimensiuneFisierExistent(const std::string& cale) {
    std::ifstream in(cale.c_str(), std::ios::ate | std::ios::binary);
    if (!in.is_open()) {
        return 0;
    }
    const std::streampos pos = in.tellg();
    return (pos > 0) ? static_cast<std::uint64_t>(pos) : 0;
}

std::string formateazaLinieSenzor(const std::string& timestamp, const Senzor& senzor) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << timestamp << ','
        << senzor.getId() << ',';
    return oss.str();
}
} // namespace

MemorieSD::MemorieSD(const std::string& prefixFisier_,
                     std::size_t capacitateBuffer_,
                     std::uint64_t maxBytesFisier_,
                     std::uint64_t capacitateTotalaBytes_,
                     bool scriePeDisc_)
    : prefixFisier(prefixFisier_.empty() ? "LOG" : prefixFisier_),
      numeFisierCurent(""),
      capacitateBuffer((capacitateBuffer_ < 1) ? 1 : capacitateBuffer_),
      maxBytesFisier((maxBytesFisier_ < 128ULL) ? 128ULL : maxBytesFisier_),
      capacitateTotalaBytes((capacitateTotalaBytes_ < 64ULL) ? 64ULL : capacitateTotalaBytes_),
      spatiuOcupatBytes(0),
      bytesFisierCurent(0),
      indexFisier(1),
      liniiFisierCurent(0),
      totalLiniiScrise(0),
      esteMontat(true),
      scriePeDisc(scriePeDisc_),
      antetScris(false),
      bufferLinii(),
      ultimaEroare("") {
    numeFisierCurent = genereazaNumeFisier(prefixFisier, indexFisier);
}

MemorieSD::MemorieSD(const MemorieSD& other)
    : prefixFisier(other.prefixFisier),
      numeFisierCurent(other.numeFisierCurent),
      capacitateBuffer(other.capacitateBuffer),
      maxBytesFisier(other.maxBytesFisier),
      capacitateTotalaBytes(other.capacitateTotalaBytes),
      spatiuOcupatBytes(other.spatiuOcupatBytes),
      bytesFisierCurent(other.bytesFisierCurent),
      indexFisier(other.indexFisier),
      liniiFisierCurent(other.liniiFisierCurent),
      totalLiniiScrise(other.totalLiniiScrise),
      esteMontat(other.esteMontat),
      scriePeDisc(other.scriePeDisc),
      antetScris(other.antetScris),
      bufferLinii(other.bufferLinii),
      ultimaEroare(other.ultimaEroare) {}

MemorieSD& MemorieSD::operator=(const MemorieSD& other) {
    if (this != &other) {
        prefixFisier = other.prefixFisier;
        numeFisierCurent = other.numeFisierCurent;
        capacitateBuffer = other.capacitateBuffer;
        maxBytesFisier = other.maxBytesFisier;
        capacitateTotalaBytes = other.capacitateTotalaBytes;
        spatiuOcupatBytes = other.spatiuOcupatBytes;
        bytesFisierCurent = other.bytesFisierCurent;
        indexFisier = other.indexFisier;
        liniiFisierCurent = other.liniiFisierCurent;
        totalLiniiScrise = other.totalLiniiScrise;
        esteMontat = other.esteMontat;
        scriePeDisc = other.scriePeDisc;
        antetScris = other.antetScris;
        bufferLinii = other.bufferLinii;
        ultimaEroare = other.ultimaEroare;
    }
    return *this;
}

MemorieSD::~MemorieSD() {
    if (esteMontat && !bufferLinii.empty()) {
        flushBuffer();
    }
    std::cout << "[LOG] Destructor MemorieSD apelat.\n";
}

std::string MemorieSD::genereazaNumeFisier(const std::string& prefix, int index) {
    std::string prefixValid;
    for (std::size_t i = 0; i < prefix.size() && prefixValid.size() < 3; ++i) {
        char c = prefix[i];
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - ('a' - 'A'));
        }
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            prefixValid.push_back(c);
        }
    }
    if (prefixValid.empty()) {
        prefixValid = "LOG";
    }

    int idxValid = index;
    if (idxValid < 1) {
        idxValid = 1;
    }
    if (idxValid > MAX_INDEX_FISIER) {
        idxValid = MAX_INDEX_FISIER;
    }

    std::ostringstream oss;
    oss << prefixValid << '_' << std::setw(4) << std::setfill('0') << idxValid << ".CSV";
    return oss.str();
}

std::string MemorieSD::escapeCSV(const std::string& text) {
    bool necesitaGhilimele = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            necesitaGhilimele = true;
            break;
        }
    }
    if (!necesitaGhilimele) {
        return text;
    }

    std::string rezultat = "\"";
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '"') {
            rezultat += "\"\"";
        } else {
            rezultat.push_back(text[i]);
        }
    }
    rezultat.push_back('"');
    return rezultat;
}

void MemorieSD::rotesteFisier() {
    if (indexFisier < MAX_INDEX_FISIER) {
        ++indexFisier;
    }
    numeFisierCurent = genereazaNumeFisier(prefixFisier, indexFisier);
    bytesFisierCurent = 0;
    liniiFisierCurent = 0;
    antetScris = false;
}

bool MemorieSD::inregistreazaSnapshotCSV(const ModulRTC& rtc, const std::vector<Senzor*>& senzori) {
    if (!esteMontat) {
        ultimaEroare = "Cardul SD nu este montat.";
        return false;
    }

    const std::string timestamp = escapeCSV(rtc.genereazaTimestamp());
    for (std::size_t i = 0; i < senzori.size(); ++i) {
        const Senzor* s = senzori[i];
        if (s == nullptr || !s->getEsteActiv()) {
            continue;
        }

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << formateazaLinieSenzor(timestamp, *s)
            << escapeCSV(s->getNume()) << ','
            << s->getValoareCurenta() << ','
            << escapeCSV(s->getUnitateMasura()) << ','
            << s->getPragCritic() << ','
            << (s->esteInStareCritica() ? 1 : 0);

        bufferLinii.push_back(oss.str());

        if (bufferLinii.size() >= capacitateBuffer) {
            if (!flushBuffer()) {
                return false;
            }
        }
    }

    return true;
}

bool MemorieSD::flushBuffer() {
    if (!esteMontat) {
        ultimaEroare = "Cardul SD nu este montat.";
        return false;
    }
    if (bufferLinii.empty()) {
        return true;
    }

    for (std::size_t i = 0; i < bufferLinii.size(); ++i) {
        const std::string& linie = bufferLinii[i];

        if (!antetScris && scriePeDisc) {
            bytesFisierCurent = dimensiuneFisierExistent(numeFisierCurent);
            antetScris = (bytesFisierCurent > 0);
        }

        while (bytesFisierCurent > 0 &&
               (bytesFisierCurent + static_cast<std::uint64_t>(linie.size() + 1) > maxBytesFisier)) {
            if (indexFisier >= MAX_INDEX_FISIER) {
                ultimaEroare = "Limita maxima de fisiere de log a fost atinsa.";
                bufferLinii.erase(bufferLinii.begin(),
                                  bufferLinii.begin() + static_cast<std::ptrdiff_t>(i));
                return false;
            }
            rotesteFisier();
            if (scriePeDisc) {
                bytesFisierCurent = dimensiuneFisierExistent(numeFisierCurent);
                antetScris = (bytesFisierCurent > 0);
            }
        }

        const std::uint64_t bytesAntet = antetScris ? 0ULL : static_cast<std::uint64_t>(ANTET_CSV.size() + 1);
        const std::uint64_t bytesNecesari = bytesAntet + static_cast<std::uint64_t>(linie.size() + 1);

        if (spatiuOcupatBytes + bytesNecesari > capacitateTotalaBytes) {
            ultimaEroare = "Spatiu insuficient pe cardul SD.";
            bufferLinii.erase(bufferLinii.begin(),
                              bufferLinii.begin() + static_cast<std::ptrdiff_t>(i));
            return false;
        }

        if (scriePeDisc) {
            std::ofstream out(numeFisierCurent.c_str(), std::ios::out | std::ios::app | std::ios::binary);
            if (!out.is_open()) {
                ultimaEroare = "Nu s-a putut deschide fisierul: " + numeFisierCurent;
                bufferLinii.erase(bufferLinii.begin(),
                                  bufferLinii.begin() + static_cast<std::ptrdiff_t>(i));
                return false;
            }
            if (!antetScris) {
                out << ANTET_CSV << '\n';
            }
            out << linie << '\n';
            out.flush();
            if (!out.good()) {
                ultimaEroare = "Eroare la scrierea in fisierul: " + numeFisierCurent;
                bufferLinii.erase(bufferLinii.begin(),
                                  bufferLinii.begin() + static_cast<std::ptrdiff_t>(i));
                return false;
            }
        }

        antetScris = true;
        bytesFisierCurent += bytesNecesari;
        spatiuOcupatBytes += bytesNecesari;
        ++liniiFisierCurent;
        ++totalLiniiScrise;
    }

    bufferLinii.clear();
    ultimaEroare.clear();
    return true;
}

bool MemorieSD::monteazaCard() {
    esteMontat = true;
    ultimaEroare.clear();
    return true;
}

bool MemorieSD::demonteazaCard() {
    const bool ok = flushBuffer();
    esteMontat = false;
    return ok;
}

bool MemorieSD::pregatesteSafeShutdown() {
    if (!esteMontat) {
        return true;
    }
    const bool ok = flushBuffer();
    esteMontat = false;
    return ok;
}

void MemorieSD::afiseazaStare() const {
    std::cout << "[Memorie SD] Montat: " << (esteMontat ? "DA" : "NU")
              << " | Fisier: " << numeFisierCurent
              << " | Scriere disc: " << (scriePeDisc ? "DA" : "SIMULAT")
              << " | Buffer: " << bufferLinii.size() << '/' << capacitateBuffer
              << " | Linii totale: " << totalLiniiScrise
              << " | Fisier curent: " << bytesFisierCurent << '/' << maxBytesFisier << " B\n";
    if (!ultimaEroare.empty()) {
        std::cout << "  [Memorie SD] Ultima eroare: " << ultimaEroare << "\n";
    }
}

const std::string& MemorieSD::getNumeFisierCurent() const { return numeFisierCurent; }
int MemorieSD::getIndexFisier() const { return indexFisier; }
std::size_t MemorieSD::getDimensiuneBuffer() const { return bufferLinii.size(); }
std::uint64_t MemorieSD::getSpatiuOcupatBytes() const { return spatiuOcupatBytes; }
std::uint64_t MemorieSD::getBytesFisierCurent() const { return bytesFisierCurent; }
int MemorieSD::getLiniiFisierCurent() const { return liniiFisierCurent; }
std::uint64_t MemorieSD::getTotalLiniiScrise() const { return totalLiniiScrise; }
bool MemorieSD::getEsteMontat() const { return esteMontat; }
const std::string& MemorieSD::getUltimaEroare() const { return ultimaEroare; }