// Main ships no test framework on purpose: plain assert / static_assert only.
// Full framework examples live on tests/gtest and tests/Boost-ext-ut branches.

// assert() disappears when NDEBUG is defined (Release, RelWithDebInfo): the
// binary would exit 0 having checked nothing, and CI would call that a pass.
// Keep the checks on in every build type.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "BufferCircular.h"
#include "DesignPatterns.h"
#include "Example.h"      // the library under test; include/ comes from oop
#include "ExceptiiSistem.h"
#include "MemorieSD.h"
#include "ModulGPS.h"
#include "ModulRTC.h"
#include "SenzorAQI.h"
#include "SenzorIluminat.h"
#include "SenzorIMU.h"
#include "SenzorPresiuneSonora.h"
#include "SenzorUV.h"
#include "UnitateCentrala.h"
#include "WeatherAPI.h"

static_assert(Example::limit > 0, "the invariant below assumes a positive limit");

namespace {

bool aproapeEgale(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) < eps;
}

void testeazaSenzori() {
    SenzorIMU imu(3, "IMU Test", 0.8, 20);
    imu.actualizeazaDateComplete(0.25, -0.5, 12.0);
    assert(imu.getId() == 3);
    assert(imu.getNume() == "IMU Test");
    assert(!imu.getUnitateMasura().empty());
    assert(imu.getTimpRaspunsMs() == 20);
    assert(imu.getEsteActiv());
    assert(aproapeEgale(imu.getAcceleratieLongitudinala(), -0.5));
    assert(aproapeEgale(imu.getVitezaUnghiulara(), 12.0));
    imu.setPragCritic(1.2);
    assert(aproapeEgale(imu.getPragCritic(), 1.2));
    imu.setPragCritic(std::numeric_limits<double>::quiet_NaN());
    assert(aproapeEgale(imu.getPragCritic(), 1.2));
    imu.setActiv(false);
    assert(!imu.getEsteActiv());
    imu.setActiv(true);
    imu.afiseazaStare();
    assert(!imu.esteInStareCritica());
    assert(!imu.genereazaMesajVocal().empty());

    ModulGPS gps(5, "GPS Test", 130.0, 50.0, 1000);
    gps.actualizeazaDateGPS(60.0, 44.4268, 26.1025);
    gps.actualizeazaValoare(80.0);
    assert(aproapeEgale(gps.getLatitudine(), 44.4268));
    assert(aproapeEgale(gps.getLongitudine(), 26.1025));
    assert(aproapeEgale(gps.getPragVitezaCroaziera(), 50.0));
    assert(std::isfinite(gps.getVariatieViteza()));
    assert(!gps.esteInStareCritica());
    assert(!gps.genereazaMesajVocal().empty());
    assert(!gps.analizeazaFuziuneDinamica(imu).empty());

    ModulRTC rtc(6, "RTC Test", 365.0, 0.08, 1000);
    rtc.actualizeazaTimpSiUzura("2026-12-30", "12:00:00", 200.0);
    assert(rtc.getDataCurenta() == "2026-12-30");
    assert(rtc.getOraCurenta() == "12:00:00");
    assert(rtc.genereazaTimestamp() == "[2026-12-30 12:00:00]");
    assert(aproapeEgale(rtc.getVibratieReferintaInitiala(), 0.08));
    assert(!rtc.esteInStareCritica());
    assert(!rtc.genereazaMesajVocal().empty());
    assert(!rtc.analizeazaImbatranireComponente(imu).empty());
    rtc.actualizeazaValoare(400.0);
    assert(rtc.esteInStareCritica());

    SenzorPresiuneSonora mic(4, "Mic Test", 85.0, 20);
    mic.actualizeazaSpectruFFT(88.0, 250.0);
    assert(aproapeEgale(mic.getFrecventaDominantaHz(), 250.0));
    assert(!mic.genereazaMesajVocal().empty());
    assert(!mic.analizeazaFuziuneVibroAcustica(imu).empty());
    mic.actualizeazaValoare(50.0);
    assert(!mic.esteInStareCritica());

    SenzorAQI aqi(9, "AQI Test", 151.0, SenzorAQI::TIMP_BSEC_LP_MS);
    aqi.actualizeazaDateComplete(80.0, 3, 1013.25, 50000.0, 600.0, 0.8);
    aqi.actualizeazaDateComplete(180.0, 3, 1010.0, 20000.0, 1100.0, 2.2);
    assert(aqi.getAcurateteIAQ() == 3);
    assert(aqi.esteCalibratBSEC());
    assert(aproapeEgale(aqi.getPresiuneHpa(), 1010.0));
    assert(aproapeEgale(aqi.getRezistentaGazOhm(), 20000.0));
    assert(aproapeEgale(aqi.getECO2Ppm(), 1100.0));
    assert(aproapeEgale(aqi.getBVocPpm(), 2.2));
    assert(!aqi.getCategorieIAQ().empty());
    assert(!aqi.getDescriereAcuratete().empty());
    assert(std::isfinite(aqi.calculeazaAltitudineEstimata(1013.25)));
    assert(std::isfinite(aqi.getVariatieIAQ()));
    assert(std::isfinite(aqi.getVariatiePresiuneHpa()));
    assert(aqi.esteScadereBruscaPresiune(1.5));
    assert(aqi.esteInStareCritica());
    assert(!aqi.genereazaMesajVocal().empty());
    aqi.actualizeazaValoare(90.0);
    aqi.afiseazaStare();

    SenzorIluminat lum(7, "Iluminat Test", 80.0, 300.0, 3,
                       SenzorIluminat::ModMasura::H_RES, SenzorIluminat::MTREG_DEFAULT);
    lum.setMtreg(SenzorIluminat::MTREG_MIN);
    assert(lum.getMtreg() == SenzorIluminat::MTREG_MIN);
    lum.setModMasura(SenzorIluminat::ModMasura::L_RES);
    assert(lum.getModMasura() == SenzorIluminat::ModMasura::L_RES);
    assert(aproapeEgale(lum.getPragZiLux(), 300.0));
    assert(lum.getLimitaSaturatieLux() > 0.0);
    const double luxConvertit = SenzorIluminat::convertesteRawInLux(
        1200u, SenzorIluminat::MTREG_DEFAULT, SenzorIluminat::ModMasura::H_RES);
    assert(luxConvertit > 0.0);
    lum.actualizeazaValoare(500.0);
    assert(!lum.esteInSaturatie());
    assert(!lum.esteModNoapte());
    assert(!lum.esteInStareCritica());
    const int lumUI = lum.getLuminozitateRecomandataUI();
    assert(lumUI >= 0 && lumUI <= 100);
    assert(!lum.genereazaMesajVocal().empty());
    lum.afiseazaStare();

    SenzorUV uv(8, "UV Test", 6.0, SenzorUV::TIMP_MASURA_18BIT_MS,
                SenzorUV::CastigUV::X18, SenzorUV::REZOLUTIE_DEFAULT_BIT, 1.0);
    uv.setModCanal(SenzorUV::ModCanal::ALS);
    assert(uv.getModCanal() == SenzorUV::ModCanal::ALS);
    uv.setModCanal(SenzorUV::ModCanal::UVS);
    assert(uv.getModCanal() == SenzorUV::ModCanal::UVS);
    uv.setCastig(SenzorUV::CastigUV::X6);
    assert(uv.getCastig() == SenzorUV::CastigUV::X6);
    uv.setRezolutieBiti(SenzorUV::REZOLUTIE_MAX_BIT);
    assert(uv.getRezolutieBiti() == SenzorUV::REZOLUTIE_MAX_BIT);
    uv.setFactorFereastra(1.5);
    assert(aproapeEgale(uv.getFactorFereastra(), 1.5));
    const double uviRaw = SenzorUV::convertesteRawInUVI(
        2300u, SenzorUV::CastigUV::X18, SenzorUV::REZOLUTIE_MAX_BIT, 1.0);
    assert(uviRaw > 0.0);
    uv.actualizeazaDateUV(4600u);
    assert(uv.getUvsRaw() > 0.0);
    uv.actualizeazaValoare(3.0);
    assert(std::isfinite(uv.getVariatieUVI()));
    assert(!uv.getNivelRiscUV().empty());
    assert(!uv.esteInStareCritica());
    assert(!uv.genereazaMesajVocal().empty());
    assert(std::isfinite(uv.calculeazaRaportUVPerKlux(lum)));
    uv.afiseazaStare();
}

void testeazaMemorieSD() {
    MemorieSD sd("TST", 5, 1024ULL, 65536ULL, false);
    assert(MemorieSD::genereazaNumeFisier("TST", 1) == "TST_0001.CSV");
    assert(sd.getNumeFisierCurent() == "TST_0001.CSV");
    assert(sd.getIndexFisier() == 1);
    assert(sd.getEsteMontat());

    ModulRTC rtc(6, "RTC Test");
    SenzorIMU imu(3, "IMU Test", 0.8);
    std::vector<Senzor*> senzori{&imu};

    bool ok = sd.inregistreazaSnapshotCSV(rtc, senzori);
    assert(ok);
    assert(sd.getDimensiuneBuffer() == 1u);

    ok = sd.flushBuffer();
    assert(ok);
    assert(sd.getDimensiuneBuffer() == 0u);
    assert(sd.getSpatiuOcupatBytes() > 0u);
    assert(sd.getBytesFisierCurent() > 0u);
    assert(sd.getLiniiFisierCurent() == 1);
    assert(sd.getTotalLiniiScrise() == 1u);

    ok = sd.demonteazaCard();
    assert(ok);
    assert(!sd.getEsteMontat());

    ok = sd.inregistreazaSnapshotCSV(rtc, senzori);
    assert(!ok);
    assert(!sd.getUltimaEroare().empty());

    ok = sd.monteazaCard();
    assert(ok);
    assert(sd.getEsteMontat());
    assert(sd.getUltimaEroare().empty());
    sd.afiseazaStare();

    ok = sd.pregatesteSafeShutdown();
    assert(ok);
    assert(!sd.getEsteMontat());
}

void testeazaWeatherAPI() {
    WeatherAPI api("Buzau", 45.15, 26.82);
    api.actualizeazaLocatie(44.4268, 26.1025, "Bucuresti");
    assert(api.getOras() == "Bucuresti");
    assert(aproapeEgale(api.getLatitudine(), 44.4268));
    assert(aproapeEgale(api.getLongitudine(), 26.1025));

    bool ok = api.actualizeazaDateMeteo(2.0, 85.0, 1016.0, 15.0, 2.0, 40.0,
                                        WeatherAPI::StareMeteo::PLOAIE, 10);
    assert(ok);
    assert(api.getEsteOnline());
    assert(api.getAreDateValide());
    assert(api.suntDateValideSiProaspete());
    assert(aproapeEgale(api.getTempExterioaraC(), 2.0));
    assert(aproapeEgale(api.getUmiditateExterioara(), 85.0));
    assert(aproapeEgale(api.getPresiuneNivelMareHpa(), 1016.0));
    assert(aproapeEgale(api.getPresiuneReferintaHpa(), 1016.0));
    assert(aproapeEgale(api.getVitezaVantKmh(), 15.0));
    assert(aproapeEgale(api.getIndiceUVExtern(), 2.0));
    assert(aproapeEgale(api.getAqiExterior(), 40.0));
    assert(api.getStareMeteo() == WeatherAPI::StareMeteo::PLOAIE);
    assert(api.getDescriereStareMeteo() == "Ploaie");
    assert(api.getVechimeDateSecunde() == 10);
    assert(api.esteRiscPolei());

    api += 50;
    assert(api.getVechimeDateSecunde() == 60);
    api.actualizeazaVechimeDate(120);
    assert(api.getVechimeDateSecunde() == 120);

    WeatherAPI api2("Bucuresti", 44.4268, 26.1025,
                    "temp=2.0;hum=85.0;p0=1016.0;wind=15.0;uv=2.0;aqi=40.0;cond=PLOAIE");
    assert(api == api2);

    std::istringstream in("temp=20.0;hum=50.0;p0=1013.25;wind=5.0;uv=6.0;aqi=30.0;cond=SENIN");
    ok = static_cast<bool>(in >> api2);
    assert(ok);
    assert(api2.getStareMeteo() == WeatherAPI::StareMeteo::SENIN);

    std::ostringstream out;
    out << api2;
    assert(!out.str().empty());
    api2.afiseazaStare();

    SenzorAQI aqi(9, "AQI Test");
    aqi.actualizeazaDateComplete(180.0, 3, 1005.0);
    assert(std::isfinite(api2.calculeazaAltitudineCalibrata(aqi)));
    assert(api2.recomandaAerisire(aqi));
    assert(!api2.recomandaVentilatie(aqi).empty());

    SenzorUV uv(8, "UV Test");
    uv.actualizeazaValoare(1.5);
    assert(!api2.valideazaUVCuExterior(uv).empty());

    api2.seteazaOffline("Test offline");
    assert(!api2.getEsteOnline());
    assert(api2.getUltimaEroare() == "Test offline");
}

void testeazaBufferSiExceptii() {
    BufferCircular<double> buf(2);
    assert(buf.esteGol());
    assert(!buf.estePlin());
    assert(buf.getDimensiune() == 0u);
    assert(buf.getCapacitateMaxima() == 2u);
    assert(aproapeEgale(buf.calculeazaMedia(), 0.0));

    buf.adauga(10.0);
    buf += 20.0;
    assert(buf.estePlin());
    assert(buf.getDimensiune() == 2u);
    assert(aproapeEgale(buf.getCelMaiVechi(), 10.0));
    assert(aproapeEgale(buf.getUltimul(), 20.0));
    assert(aproapeEgale(buf[0], 10.0));
    assert(aproapeEgale(buf.calculeazaMedia(), 15.0));

    buf.adauga(30.0);
    assert(aproapeEgale(buf.getCelMaiVechi(), 20.0));
    assert(aproapeEgale(buf.getUltimul(), 30.0));
    assert(aproapeEgale(buf.calculeazaMedia(), 25.0));

    double suma = 0.0;
    for (double v : buf) {
        suma += v;
    }
    assert(aproapeEgale(suma, 50.0));

    std::ostringstream oss;
    oss << buf;
    assert(oss.str() == "[20, 30]");

    buf.goleste();
    assert(buf.esteGol());

    EroareSistemAuto::reseteazaContorExceptii();
    assert(EroareSistemAuto::getNumarTotalExceptii() == 0u);
    assert(!EroareSistemAuto::formateazaMesaj("Mod", 42, "Mesaj").empty());

    bool prins = false;
    try {
        throw EroareValidareDate("Date invalide", "TestMod", 105);
    } catch (const EroareValidareDate& ex) {
        prins = true;
        assert(ex.getModul() == "TestMod");
        assert(ex.getMesajDetaliat() == "Date invalide");
        assert(ex.getCodEroare() == 105);
        assert(ex.what() != nullptr);
    }
    assert(prins);
    assert(EroareSistemAuto::getNumarTotalExceptii() >= 1u);

    prins = false;
    try {
        BufferCircular<int> invalid(0);
        (void)invalid;
    } catch (const EroareValidareDate&) {
        prins = true;
    }
    assert(prins);

    prins = false;
    try {
        throw EroareStocareSD("Eroare SD", 205);
    } catch (const EroareStocareSD& ex) {
        prins = true;
        assert(ex.getCodEroare() == 205);
    }
    assert(prins);

    prins = false;
    try {
        throw EroareProtocolUART("Eroare UART", 305);
    } catch (const EroareProtocolUART& ex) {
        prins = true;
        assert(ex.getCodEroare() == 305);
    }
    assert(prins);

    EroareSistemAuto::reseteazaContorExceptii();
}

void testeazaDesignPatterns() {
    Alerta a1{PrioritateAlerta::LOW, "TestLow", "Mesaj low"};
    Alerta a2{PrioritateAlerta::HIGH, "TestHigh", "Mesaj high"};
    assert(!prioritateToString(PrioritateAlerta::HIGH).empty());

    std::ostringstream ossAlerta;
    ossAlerta << a2;
    assert(!ossAlerta.str().empty());

    ObservatorConsolaTTS obsTTS(true);
    assert(obsTTS.getActiv());
    obsTTS.setActiv(false);
    assert(!obsTTS.getActiv());
    obsTTS.laAlertaEmisa(a2, 1.0);

    ObservatorStatistici obsStats;
    obsStats.laAlertaEmisa(a1, 2.0);
    obsStats.laAlertaEmisa(a2, 5.0);
    assert(obsStats.getTotalNotificari() == 2u);
    assert(obsStats.getNumarPentruPrioritate(PrioritateAlerta::HIGH) == 1);
    assert(aproapeEgale(obsStats.getTimpUltimaNotificareSec(), 5.0));
    assert(obsStats.getUltimaSursa() == "TestHigh");
    obsStats.afiseazaRezumat();
    obsStats.reseteaza();
    assert(obsStats.getTotalNotificari() == 0u);

    std::vector<Alerta> alerte{a1, a2};
    StrategieSiguranta stratSig;
    assert(!stratSig.getNume().empty());
    assert(stratSig.calculeazaScorPrioritate(a2) > stratSig.calculeazaScorPrioritate(a1));
    stratSig.sorteaza(alerte);
    auto clonaSig = stratSig.cloneaza();
    assert(clonaSig != nullptr);

    StrategieConfort stratConf;
    assert(!stratConf.getNume().empty());
    assert(stratConf.calculeazaScorPrioritate(a1) >= 0);
    stratConf.sorteaza(alerte);
    auto clonaConf = stratConf.cloneaza();
    assert(clonaConf != nullptr);
}

void testeazaUnitateCentrala() {
    SenzorIMU imu(3, "IMU Test", 0.8);
    ModulRTC rtc(6, "RTC Test");
    SenzorIluminat lum(7, "Iluminat Test");
    SenzorUV uv(8, "UV Test");
    SenzorAQI aqi(9, "AQI Test");
    ObservatorStatistici obs;

    MemorieSD sdCustom("TST", 5, 1024ULL, 65536ULL, false);
    WeatherAPI apiCustom("Bucuresti", 44.4268, 26.1025);
    UnitateCentrala uc("Sistem Test", 10.0, sdCustom, apiCustom);

    uc.conecteazaSenzori(nullptr, nullptr, &imu, nullptr, nullptr, &rtc, &lum, &uv, &aqi);
    assert(!UnitateCentrala::prioritateToString(PrioritateAlerta::MEDIUM).empty());

    const UnitateCentrala& ucConst = uc;
    assert(!ucConst.getMemorieSD().getNumeFisierCurent().empty());
    assert(!ucConst.getWeatherAPI().getOras().empty());
    const MemorieSD& sdUnitate = uc.getMemorieSD();
    assert(sdUnitate.getEsteMontat());

    bool okMeteo = uc.getWeatherAPI().actualizeazaDateMeteo(
        1.0, 90.0, 1015.0, 10.0, 1.0, 20.0, WeatherAPI::StareMeteo::PLOAIE, 0);
    assert(okMeteo);

    uc.setStrategiePrioritizare(std::make_unique<StrategieConfort>());
    assert(!uc.getNumeStrategiePrioritizare().empty());
    uc.setStrategiePrioritizare(std::make_unique<StrategieSiguranta>());

    uc.setCooldownTTSSec(15.0);
    assert(aproapeEgale(uc.getCooldownTTSSec(), 15.0));
    uc.setCooldownTTSSec(-5.0);
    assert(aproapeEgale(uc.getCooldownTTSSec(), 15.0));

    uc.adaugaObservator(&obs);
    assert(uc.getNumarObservatori() == 1u);

    const auto alerte = uc.evalueazaAlerte();
    assert(!alerte.empty());

    bool aEmis = false;
    const Alerta prima = uc.executaCiclu(1.0, aEmis, true);
    assert(aEmis);
    assert(prima.prioritate == PrioritateAlerta::HIGH);
    assert(obs.getTotalNotificari() == 1u);
    assert(!uc.getUltimulMesajTTS().empty());
    assert(uc.getUltimaPrioritateEmisa() == PrioritateAlerta::HIGH);
    assert(uc.getTotalMesajeTTSEmise() == 1);
    assert(uc.getTotalAlerteSuprimateCooldown() == 0);
    assert(!uc.getAlerteActive().empty());
    assert(uc.getIstoricAlerteTTS().getDimensiune() == 1u);
    assert(!uc.getStatisticiAlertePeSursa().empty());
    assert(uc.numaraAlerteCelPutin(PrioritateAlerta::HIGH) >= 1u);

    (void)uc.executaCiclu(2.0, aEmis, false);
    assert(!aEmis);
    assert(uc.getTotalAlerteSuprimateCooldown() == 1);

    uc.reseteazaCooldownTTS();
    uc.eliminaObservator(&obs);
    assert(uc.getNumarObservatori() == 0u);

    const int nrOptimizati = uc.optimizeazaSenzoriOpticiPentruSoare();
    assert(nrOptimizati >= 0);
    const double scorRisc = uc.calculeazaScorRiscAmbiental();
    assert(scorRisc >= 0.0 && scorRisc <= 100.0);
    const auto recomandari = uc.genereazaRecomandariCalibrare();
    assert(recomandari.size() <= 9u);
    const auto critici = uc.getSenzoriCritici();
    assert(critici.size() <= 9u);

    const std::string pachet = uc.genereazaPachetUART();
    assert(UnitateCentrala::valideazaChecksumUART(pachet));
    assert(!UnitateCentrala::valideazaChecksumUART("invalid"));

    uc.afiseazaPanouUI();
    uc.afiseazaStatisticiAlerte();

    UnitateCentrala ucCopie(uc);
    assert(ucCopie.getSistemActiv());
    UnitateCentrala ucAtribuire;
    ucAtribuire = ucCopie;
    assert(ucAtribuire.getSistemActiv());

    const bool okOprire = uc.opresteInSiguranta();
    assert(okOprire);
    assert(!uc.getSistemActiv());
}

} // namespace

// checked through the public interface only: the helper behind the invariant is
// file-local in src/Example.cpp and cannot even be named here
int main() {
    Example e;
    assert(e.value() == 0);

    e.add(7);
    assert(e.value() == 7);
    e.add(-7);
    assert(e.value() == 0);

    bool threw = false;
    try {
        e.add(-1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw && "add() must refuse to go below 0");
    assert(e.value() == 0 && "a failed call leaves the object untouched");

    threw = false;
    try {
        e.add(Example::limit + 1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw && "add() must refuse to go above limit");

    threw = false;
    try {
        Example broken{Example::limit + 1};
        (void) broken;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw && "the constructor must not hand out a broken object either");

    try {
        testeazaSenzori();
        testeazaMemorieSD();
        testeazaWeatherAPI();
        testeazaBufferSiExceptii();
        testeazaDesignPatterns();
        testeazaUnitateCentrala();
    } catch (const std::exception& ex) {
        std::cerr << "Exceptie neasteptata in teste: " << ex.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Exceptie necunoscuta in teste.\n";
        return 1;
    }

    return 0;
}