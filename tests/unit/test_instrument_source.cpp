// MG-514 instrument source decision (Qt-free core through QtTest): the full source x FluidSynth-state table, stable
// names, and SoundFont rights taken only from recorded approvals (deduplicated, sorted).
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/export/instrument_source.h"

using namespace mg;
using namespace mg::exporter;

class TestInstrumentSource : public QObject {
    Q_OBJECT
private slots:
    void namesRoundTrip() {
        for (auto s : {InstrumentSource::Automatic, InstrumentSource::Oscillator, InstrumentSource::FluidSynth})
            QCOMPARE(instrumentSourceFromName(instrumentSourceName(s)).value(), s);
        QCOMPARE(QString::fromStdString(instrumentSourceFromName("download").error().code), QString("instrument.bad_source"));
        QCOMPARE(QString::fromStdString(instrumentSourceFromName("").error().code), QString("instrument.bad_source"));
    }

    void decisionTable_data() {
        QTest::addColumn<int>("source");
        QTest::addColumn<bool>("configured");
        QTest::addColumn<bool>("usable");
        QTest::addColumn<bool>("useFluid");
        QTest::addColumn<bool>("fellBack");
        QTest::addColumn<QString>("code");
        QTest::addColumn<QString>("bannerStart");
        const int A = int(InstrumentSource::Automatic), O = int(InstrumentSource::Oscillator), F = int(InstrumentSource::FluidSynth);
        QTest::newRow("oscillator, fluid usable") << O << true << true << false << false << "instrument.oscillator_selected" << "Original oscillator";
        QTest::newRow("oscillator, nothing") << O << false << false << false << false << "instrument.oscillator_selected" << "Original oscillator";
        QTest::newRow("fluid, usable") << F << true << true << true << false << "fluidsynth.ok" << "FluidSynth with an approved";
        QTest::newRow("fluid, unapproved") << F << true << false << false << true << "soundfont.unapproved" << "FluidSynth was selected but cannot be used";
        QTest::newRow("fluid, not configured") << F << false << false << false << true << "fluidsynth.not_configured" << "FluidSynth was selected but cannot be used";
        QTest::newRow("automatic, usable") << A << true << true << true << false << "fluidsynth.ok" << "Automatic: FluidSynth with";
        QTest::newRow("automatic, nothing") << A << false << false << false << false << "fluidsynth.not_configured" << "Automatic: original oscillator";
        QTest::newRow("automatic, unapproved") << A << true << false << false << true << "soundfont.unapproved" << "Automatic: FluidSynth is configured but cannot be used";
    }
    void decisionTable() {  // SC-001
        QFETCH(int, source);
        QFETCH(bool, configured);
        QFETCH(bool, usable);
        QFETCH(bool, useFluid);
        QFETCH(bool, fellBack);
        QFETCH(QString, code);
        QFETCH(QString, bannerStart);
        FluidAvailability f;
        f.configured = configured;
        f.usable = usable;
        f.code = usable ? "fluidsynth.ok" : configured ? "soundfont.unapproved" : "fluidsynth.not_configured";
        f.reason = usable ? "ok" : configured ? "SoundFont x.sf2 is not approved" : "FluidSynth is not configured";
        const auto d = decideInstrumentSource(InstrumentSource(source), f);
        QCOMPARE(d.useFluidSynth, useFluid);
        QCOMPARE(d.fellBack, fellBack);
        QCOMPARE(QString::fromStdString(d.code), code);
        QVERIFY2(QString::fromStdString(d.banner).startsWith(bannerStart), d.banner.c_str());
        if (fellBack) {
            QVERIFY(QString::fromStdString(d.banner).contains(QString::fromStdString(f.reason)));  // the cause is named
            QVERIFY(QString::fromStdString(d.banner).contains("original oscillator"));         // and what plays instead
        }
    }

    void rightsOnlyFromApprovals() {
        std::vector<SoundFontEntry> m = {
            {"Zeta", "zeta.sf2", "MIT", std::string(64, 'B'), true, "owner"},
            {"Alpha", "alpha.sf2", "CC-BY-4.0", std::string(64, 'a'), true, "owner"},
            {"Alpha copy", "alpha2.sf2", "CC-BY-4.0", std::string(64, 'A'), true, "someone"},  // same hash, other case
            {"Pending", "p.sf2", "MIT", std::string(64, 'c'), false, "owner"},               // not approved
            {"NoLicense", "n.sf2", "", std::string(64, 'd'), true, "owner"},                 // incomplete record
            {"NoApprover", "m.sf2", "MIT", std::string(64, 'e'), true, ""},
        };
        const auto r = approvedSoundFonts(m);
        QCOMPARE(r.size(), std::size_t(2));
        QCOMPARE(QString::fromStdString(r[0].name), QString("Alpha"));
        QCOMPARE(QString::fromStdString(r[0].sha256), QString(64, 'a'));
        QCOMPARE(QString::fromStdString(r[1].name), QString("Zeta"));
        QCOMPARE(QString::fromStdString(r[1].sha256), QString(64, 'b'));  // normalised to lower case
        const QString line = QString::fromStdString(describeRights(r[0]));
        QVERIFY(line.contains("license CC-BY-4.0"));
        QVERIFY(line.contains("approved by owner"));
        QVERIFY(line.contains("aaaaaaaaaaaa..."));
        QVERIFY(approvedSoundFonts({}).empty());
    }
};

MG_QTEST_APPLESS_MAIN(test_instrument_source, TestInstrumentSource)
#include "test_instrument_source.moc"
