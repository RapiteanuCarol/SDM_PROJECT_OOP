# SDM Auto Assistant

**Autor:** Rapiteanu Carol David

**SDM Auto Assistant** este un prototip software în C++ (configurat cu CMake) care simulează logica unui asistent auto modular destinat unei arhitecturi embedded **ESP32 + Raspberry Pi** conectate prin **UART Bridge**.

Sistemul colectează telemetrie de la **9 senzori** și date meteo externe (`WeatherAPI`), aplică **fuziuni de date** între subsisteme pentru a reduce alarmele false, prioritizează alertele pe baza profilului activ (*Siguranță* / *Confort*), limitează mesajele vocale printr-un mecanism anti-spam TTS (*cooldown* + preempțiune `HIGH`), salvează snapshot-uri CSV compatibile FAT32 (`MemorieSD`) și generează cadre UART protejate cu checksum XOR.

---

## Arhitectură și diagramă UML

```mermaid
classDiagram
    class Senzor {
        <<abstract>>
        +afiseazaStare()
        +esteInStareCritica() bool
        +getValoareCurenta() double
    }

    Senzor <|-- SenzorTemperatura
    Senzor <|-- SenzorUmiditate
    Senzor <|-- SenzorIMU
    Senzor <|-- SenzorPresiuneSonora
    Senzor <|-- ModulGPS
    Senzor <|-- ModulRTC
    Senzor <|-- SenzorIluminat
    Senzor <|-- SenzorUV
    Senzor <|-- SenzorAQI

    class MemorieSD {
        +inregistreazaSnapshotCSV(rtc, senzori) bool
        +flushBuffer() bool
        +pregatesteSafeShutdown() bool
        +genereazaNumeFisier(prefix, index)$ string
    }

    class WeatherAPI {
        +parseazaRaspunsSimplificat(payload) bool
        +suntDateValideSiProaspete() bool
        +esteRiscPolei() bool
        +recomandaVentilatie(senzorAQI) string
        +valideazaUVCuExterior(senzorUV) string
    }

    class UnitateCentrala {
        +conecteazaSenzori()
        +evalueazaAlerte() vector
        +executaCiclu(timpSec, aEmisTTS, salveazaPeSD) Alerta
        +optimizeazaSenzoriOpticiPentruSoare() int
        +calculeazaScorRiscAmbiental() double
        +genereazaRecomandariCalibrare() vector
        +genereazaPachetUART() string
        +valideazaChecksumUART(pachet)$ bool
        +opresteInSiguranta() bool
    }

    class BufferCircular~T~ {
        +adauga(element)
        +getUltimul() T
        +getCelMaiVechi() T
        +calculeazaMedia() double
    }

    class IObservatorAlerta {
        <<interface>>
        +laAlertaEmisa(alerta, timpSec)
    }
    IObservatorAlerta <|.. ObservatorConsolaTTS
    IObservatorAlerta <|.. ObservatorStatistici

    class IStrategiePrioritizare {
        <<abstract>>
        +getNume() string
        +calculeazaScorPrioritate(alerta) int
        +cloneaza() unique_ptr
        +sorteaza(alerte)
    }
    IStrategiePrioritizare <|-- StrategieSiguranta
    IStrategiePrioritizare <|-- StrategieConfort

    class std_exception["std::exception"]
    class EroareSistemAuto {
        +what() char*
        +getModul() string
        +getCodEroare() int
        +getNumarTotalExceptii()$ size_t
    }
    std_exception <|-- EroareSistemAuto
    EroareSistemAuto <|-- EroareValidareDate
    EroareSistemAuto <|-- EroareStocareSD
    EroareSistemAuto <|-- EroareProtocolUART

    UnitateCentrala *-- MemorieSD : compozitie
    UnitateCentrala *-- WeatherAPI : compozitie
    UnitateCentrala *-- BufferCircular~T~ : istoric TTS
    UnitateCentrala *-- IStrategiePrioritizare : strategie activa
    UnitateCentrala o-- Senzor : agregare
    UnitateCentrala o-- IObservatorAlerta : notifica
    MemorieSD ..> ModulRTC : timestamp
    MemorieSD ..> Senzor : snapshot CSV
    WeatherAPI ..> SenzorAQI : calibrare P0
    WeatherAPI ..> SenzorUV : validare UV
```

---

## Modulele sistemului

| Modul / Clasă | Rol și model hardware simulat |
|---|---|
| `SenzorTemperatura` | Temperatură habitaclu și variație între citiri (`SHT31`) |
| `SenzorUmiditate` | Umiditate relativă, punct de rouă și risc de condens (`SHT31`) |
| `SenzorIMU` | Accelerații, vibrații și șocuri mecanice (unitate inerțială) |
| `SenzorPresiuneSonora` | Nivel acustic (dB) și analiză spectrală FFT (microfon) |
| `ModulGPS` | Viteză, coordonate și detectare frânare bruscă (UART) |
| `ModulRTC` | Timestamp și urmărirea uzurii în timp (ceas de timp real) |
| `SenzorIluminat` | Iluminare bord, histerezis zi/noapte, saturație și `MTreg` (`GY-302 / BH1750`) |
| `SenzorUV` | Indice UV, conversie raw în UVI, câștig/rezoluție și filtrare geam (`DFRobot LTR390 / SEN0540`) |
| `SenzorAQI` | Indice IAQ, acuratețe BSEC, presiune atmosferică și `eCO2` estimat (`Pimoroni BME680`) |
| `WeatherAPI` | Date meteo externe, validare cache, risc de polei și presiune de referință `P0` |
| `MemorieSD` | Logger CSV în buffer cu rotație automată (`LOG_0001.CSV`, FAT32 8.3) și *safe shutdown* |
| `UnitateCentrala` | Orchestrează evaluarea alertelor, profilul de prioritizare, cooldown-ul TTS, logarea SD și cadrul UART |

---

## Fuziuni de date și logică principală

- **Microclimat (`SHT31`):** combină temperatura și umiditatea pentru a calcula punctul de rouă și a semnala riscul de aburire a geamurilor.
- **Fuziune solară (`LTR390 + BH1750 + SHT31`):** calculează raportul `UV / klx` pentru a deosebi radiația solară directă (geam deschis) de efectul de seră (geam închis + temperatură mare).
- **Fuziune dinamică (`GPS + IMU`):** deosebește frânarea bruscă reală (șoc + scădere de viteză) de o groapă sau denivelare (șoc fără scădere de viteză) și semnalează vibrații anormale la viteză de croazieră.
- **Mentenanță temporală (`RTC + IMU`):** corelează creșterea vibrațiilor de bază cu trecerea timpului.
- **Calitate aer și meteo (`BME680 + WeatherAPI`):** decide între aerisire (aer exterior curat) și recirculare (aer exterior poluat / precipitații), validează citirea UV internă și calibrează altitudinea barometrică cu `P0`.
- **Control TTS și UART Bridge:** suprimă alertele repetate în intervalul de *cooldown*, permite preempțiunea alertelor `HIGH` și împachetează citirile în format `$TS=...;S1=...*XX` cu validare XOR.

---

## Structura proiectului

```text
.
├── app/
│   └── main.cpp             # Meniul interactiv CLI și suita completă de verificare
├── cmake/                   # Configurare compilator și flag-uri CMake
├── include/                 # Fișiere header (.h) pentru senzori și subsisteme
├── scripts/                 # Scripturi auxiliare (cmake.sh, run_valgrind.sh)
├── src/                     # Implementările (.cpp)
├── tests/                   # Testele automate CTest
├── assets/                  # Resurse copiate la build
├── tastatura.txt            # Secvență de intrări pentru rulare automată (smoke test)
└── CMakeLists.txt
```

---

## Meniul interactiv

La rularea executabilului sunt disponibile opțiunile:

- `1` — Rulează suita completă de teste automate
- `2` — Afișează panoul UI și starea celor 9 senzori
- `3` — Actualizează `WeatherAPI` din payload introdus de utilizator
- `4` — Execută un ciclu de monitorizare (`+TTS`, `+Observer`, `+SD`)
- `5` — Schimbă strategia de prioritizare (`Siguranta` / `Confort`)
- `6` — Optimizează senzorii optici și afișează recomandările de calibrare
- `7` — Afișează istoricul TTS (`BufferCircular`) și statisticile
- `8` — Generează și validează pachetul UART Bridge (inclusiv test de cadru corupt)
- `9` — Simulează scenarii (`polei`, `franare`, `efect de sera`, `noapte`, `poluare`, `reset`)
- `0` — Oprire sigură (*flush* + demontare SD) și ieșire

---

## Instrucțiuni de compilare

Proiectul este configurat cu CMake.

1. Pasul de configurare:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
# sau ./scripts/cmake.sh configure
```

Pe Windows cu GCC (Ninja):
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -G Ninja
# sau ./scripts/cmake.sh configure -g Ninja
```

Pentru a configura cu ASan (nu merge pe Windows cu GCC):
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DUSE_ASAN=ON
# sau ./scripts/cmake.sh configure -e "-DUSE_ASAN=ON"
```

2. Pasul de compilare:
```sh
cmake --build build --config Debug --parallel 6
# sau ./scripts/cmake.sh build
```

3. Pasul de testare:
```sh
ctest --test-dir build -C Debug --output-on-failure
# sau ./scripts/cmake.sh test
```

4. Pasul de instalare (opțional):
```sh
cmake --install build --config Debug --prefix install_dir
# sau ./scripts/cmake.sh install
```

Vezi și [`scripts/cmake.sh`](scripts/cmake.sh). Folderele `build/` și `install_dir/` sunt ignorate în `.gitignore`, la fel ca fișierele locale de log `LOG_*.CSV`.

---

## Instrucțiuni pentru a rula executabilul

1. Din directorul `build`:
```sh
./build/oop_main
```

Pe Windows (PowerShell / cmd), cu redirectare din `tastatura.txt`:
```powershell
chcp 65001
cmd /c ".\build\oop_main.exe < tastatura.txt"
```

2. Din directorul `install_dir` (după instalare):
```sh
./install_dir/bin/oop_main
```

3. Cu Valgrind (Linux / WSL):
```sh
RUN_INTERACTIVE=true ./scripts/run_valgrind.sh
# sau (cu intrare din tastatura.txt)
./scripts/run_valgrind.sh
```

4. Cu ASan (Linux / macOS, configurat cu `-DUSE_ASAN=ON`):
```sh
./build/oop_main
./build/oop_test
```

---

## License

The project is licensed under [AGPLv3](LICENSE).

The [template repository](https://github.com/mcmarius/oop-template) itself is licensed under [Unlicense](LICENSE.template).

---

## Resurse

- Template proiect: [mcmarius/oop-template](https://github.com/mcmarius/oop-template)
- Specificații și formule de conversie pentru senzorii simulați: `SHT31` (temperatură / umiditate și punct de rouă), `BH1750 / GY-302` (`MTreg` și saturație lux), `DFRobot LTR390 / SEN0540` (conversie raw → UVI, `Gain` / rezoluție), `Pimoroni BME680` (scala IAQ / BSEC și formula barometrică de altitudine).
- Format cadru serial cu checksum XOR (inspirat din convenția NMEA `$corp*XX`).
