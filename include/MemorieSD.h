#ifndef MEMORIE_SD_H
#define MEMORIE_SD_H

#include "ModulRTC.h"
#include "Senzor.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class MemorieSD {
public:
    // Specificatii pentru card microSD SPI formatat FAT32 (SDHC <= 32 GB)
    static constexpr std::uint32_t MAX_CAPACITATE_FAT32_GB = 32;
    static constexpr std::uint64_t CAPACITATE_MAX_FAT32_BYTES = 32ULL * 1024ULL * 1024ULL * 1024ULL;
    static constexpr std::uint64_t MAX_BYTES_FISIER_DEFAULT = 1048576ULL; // 1 MB / fisier log
    static constexpr std::size_t CAPACITATE_BUFFER_DEFAULT = 5;           // buffer mic pt. SRAM ESP32
    static constexpr int MAX_INDEX_FISIER = 9999;                         // format 8.3: LOG_0001.CSV

private:
    std::string prefixFisier;
    std::string numeFisierCurent;
    std::size_t capacitateBuffer;
    std::uint64_t maxBytesFisier;
    std::uint64_t capacitateTotalaBytes;
    std::uint64_t spatiuOcupatBytes;
    std::uint64_t bytesFisierCurent;
    int indexFisier;
    int liniiFisierCurent;
    std::uint64_t totalLiniiScrise;
    bool esteMontat;
    bool scriePeDisc;
    bool antetScris;
    std::vector<std::string> bufferLinii;
    std::string ultimaEroare;

    void rotesteFisier();
    static std::string escapeCSV(const std::string& text);

public:
    explicit MemorieSD(const std::string& prefixFisier_ = "LOG",
                       std::size_t capacitateBuffer_ = CAPACITATE_BUFFER_DEFAULT,
                       std::uint64_t maxBytesFisier_ = MAX_BYTES_FISIER_DEFAULT,
                       std::uint64_t capacitateTotalaBytes_ = CAPACITATE_MAX_FAT32_BYTES,
                       bool scriePeDisc_ = true);
    MemorieSD(const MemorieSD& other);
    MemorieSD& operator=(const MemorieSD& other);
    ~MemorieSD();

    // Formatare nume compatibil FAT32 8.3 (ex. "LOG", 1 -> "LOG_0001.CSV")
    static std::string genereazaNumeFisier(const std::string& prefix, int index);

    // Logare polimorfica a unui snapshot din toti senzorii cu timestamp de la RTC
    bool inregistreazaSnapshotCSV(const ModulRTC& rtc, const std::vector<Senzor*>& senzori);

    // Golire buffer pe disc / in contoarele simulate
    bool flushBuffer();

    // Control montare si oprire sigura la taierea contactului auto
    bool monteazaCard();
    bool demonteazaCard();
    bool pregatesteSafeShutdown();

    void afiseazaStare() const;

    const std::string& getNumeFisierCurent() const;
    int getIndexFisier() const;
    std::size_t getDimensiuneBuffer() const;
    std::uint64_t getSpatiuOcupatBytes() const;
    std::uint64_t getBytesFisierCurent() const;
    int getLiniiFisierCurent() const;
    std::uint64_t getTotalLiniiScrise() const;
    bool getEsteMontat() const;
    const std::string& getUltimaEroare() const;
};

#endif