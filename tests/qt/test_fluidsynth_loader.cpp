// MG-294 run-time loader and backend resolution, using original substitute libraries (fake_fluidsynth*.dll) so no
// FluidSynth is needed: every fallback cause (FR-004, SC-002) yields the oscillator with its own code, an approved
// SoundFont selects the sampled backend, settings persist, the user-local approval manifest is written only by an
// explicit call, the library is released when no longer referenced, and playback accepts the backend.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// The loader checks run on every platform (B3, fix round F1): the substitute libraries build as .dll, .so or .dylib, and
// the "is the module loaded" probe is GetModuleHandleW on Windows and dlopen(RTLD_NOLOAD) elsewhere. File names use the
// host library suffix; the PE bad-image cases stay Windows-only, with a PE image and a truncated host header elsewhere.
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <cmath>
#include <initializer_list>
#include <optional>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/instrument_source.h"
#include "midigenesis/export/package.h"
#include "midigenesis/qt/fluidsynth_loader.h"
#include "midigenesis/qt/playback.h"
#include "../core_standalone/fluid_mock.h"

using namespace mg;
using namespace mg::qt;

namespace {
QString writeSf(const QTemporaryDir& d, const QString& name, const QByteArray& extra = "payload") {
    QByteArray b("RIFF");
    quint32 n = static_cast<quint32>(4 + extra.size());
    b.append(reinterpret_cast<const char*>(&n), 4);
    b.append("sfbk");
    b.append(extra);
    QFile f(d.filePath(name));
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(b);
    f.close();
    return d.filePath(name);
}
QString sha(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QString::fromStdString(sha256Hex(f.readAll().toStdString()));
}
Composition piece() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2";
    r.seed = 9;
    return gen::composeSong(r).value();
}
#if defined(_WIN32)
const QString kLib = QStringLiteral(".dll");
bool moduleLoaded(const QString& path) {
    const QString native = QDir::toNativeSeparators(path);
    return GetModuleHandleW(reinterpret_cast<LPCWSTR>(native.utf16())) != nullptr;
}
#else
#if defined(__APPLE__)
const QString kLib = QStringLiteral(".dylib");
#else
const QString kLib = QStringLiteral(".so");
#endif
// RTLD_NOLOAD never loads: it returns a handle only when the library is already loaded (taking one reference, which is
// released at once).
bool moduleLoaded(const QString& path) {
    void* h = dlopen(QFile::encodeName(path).constData(), RTLD_NOW | RTLD_NOLOAD);
    if (!h) return false;
    dlclose(h);
    return true;
}
#endif
}  // namespace

class TestFluidSynthLoader : public QObject {
    Q_OBJECT
private slots:
    void loadsSubstituteLibrary() {
        auto lib = FluidSynthLibrary::load(MG_FAKE_FLUIDSYNTH);
        QVERIFY2(lib.ok(), lib.ok() ? "" : lib.error().message.c_str());
        QCOMPARE(lib.value()->version(), QString("2.9.0-mgfake"));
        QVERIFY(lib.value()->api()->missing().empty());
        QVERIFY(moduleLoaded(MG_FAKE_FLUIDSYNTH));
    }

    void libraryReleasedWhenUnreferenced() {
        std::shared_ptr<const exporter::FluidApi> api;
        {
            auto lib = FluidSynthLibrary::load(MG_FAKE_FLUIDSYNTH).value();
            api = lib->api();
        }
        QVERIFY(moduleLoaded(MG_FAKE_FLUIDSYNTH));  // the table keeps the module alive
        api.reset();
        QVERIFY(!moduleLoaded(MG_FAKE_FLUIDSYNTH));
    }

    void loadRefusals() {
        QTemporaryDir d;
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load("").error().code), QString("fluidsynth.not_configured"));
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load("libfluidsynth-3" + kLib).error().code), QString("fluidsynth.library_missing"));
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load(d.filePath("none" + kLib)).error().code), QString("fluidsynth.library_missing"));
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load(d.path()).error().code), QString("fluidsynth.library_missing"));
        QFile txt(d.filePath("notalib" + kLib));
        QVERIFY(txt.open(QIODevice::WriteOnly));
        txt.write("this is not a library");
        txt.close();
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load(d.filePath("notalib" + kLib)).error().code), QString("fluidsynth.load_failed"));
#if defined(_WIN32)
        // Images that would make Windows show a "Bad Image" dialog are refused before LoadLibrary is called.
        QByteArray mzOnly("MZ");
        mzOnly.append(QByteArray(200, '\0'));
        QByteArray x86 = mzOnly;
        x86[60] = static_cast<char>(static_cast<unsigned char>(0x80));
        x86.replace(0x80, 6, QByteArray("PE\0\0\x4c\x01", 6));  // IMAGE_FILE_MACHINE_I386
        QByteArray truncated = x86;
        truncated[0x84] = char(0x64);
        truncated[0x85] = static_cast<char>(static_cast<unsigned char>(0x86));  // looks like x64 ...
        truncated.truncate(0x86);      // ... but has no optional header or sections
        const std::initializer_list<std::pair<const char*, QByteArray>> badImages = {{"mzonly.dll", mzOnly}, {"x86.dll", x86}, {"truncated.dll", truncated}};
#else
        // Off Windows: a PE image under the host library name, and a truncated host header, are refused before dlopen.
        QByteArray pe("MZ");
        pe.append(QByteArray(200, '\0'));
#if defined(__APPLE__)
        const QByteArray truncatedHost("\xcf\xfa\xed\xfe\x0c\x00\x00\x01", 8);  // MH_MAGIC_64, CPU_TYPE_ARM64, nothing else
#else
        const QByteArray truncatedHost("\x7f" "ELF\x02\x01\x01", 7);  // ELF64 little-endian, no header body
#endif
        const QByteArray peName = ("pe" + kLib).toUtf8();
        const QByteArray truncatedName = ("truncated" + kLib).toUtf8();
        const std::initializer_list<std::pair<const char*, QByteArray>> badImages = {{peName.constData(), pe}, {truncatedName.constData(), truncatedHost}};
#endif
        for (const auto& [name, bytes] : badImages) {
            QFile f(d.filePath(QString::fromUtf8(name)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(bytes);
            f.close();
            QElapsedTimer t;
            t.start();
            auto r = FluidSynthLibrary::load(d.filePath(name));
            QCOMPARE(QString::fromStdString(r.error().code), QString("fluidsynth.load_failed"));
            // typed error, never a blocking system dialog (that would never return); 30 s, not 5 s, tolerates a loaded
            // machine (chore 2026-12-05: the 5 s bound failed under parallel load)
            QVERIFY(t.elapsed() < 30000);
        }
        auto inc = FluidSynthLibrary::load(MG_FAKE_FLUIDSYNTH_INCOMPLETE);
        QCOMPARE(QString::fromStdString(inc.error().code), QString("fluidsynth.entry_points_missing"));
        QVERIFY(QString::fromStdString(inc.error().message).contains("fluid_synth_write_float"));
        QVERIFY(!moduleLoaded(MG_FAKE_FLUIDSYNTH_INCOMPLETE));  // released after the refusal
        QCOMPARE(QString::fromStdString(FluidSynthLibrary::load(MG_FAKE_FLUIDSYNTH_OLD).error().code), QString("fluidsynth.version_unsupported"));
        // MG-4125 FR-003: a library without the pressure calls is refused, naming both (the planted optional table, PF-2,
        // would have loaded it and played the song's pressure as silence).
        auto noPressure = FluidSynthLibrary::load(MG_FAKE_FLUIDSYNTH_NO_PRESSURE);
        QVERIFY(!noPressure.ok());
        QCOMPARE(QString::fromStdString(noPressure.error().code), QString("fluidsynth.entry_points_missing"));
        QVERIFY(QString::fromStdString(noPressure.error().message).contains("fluid_synth_channel_pressure"));
        QVERIFY(QString::fromStdString(noPressure.error().message).contains("fluid_synth_key_pressure"));
        QVERIFY(!moduleLoaded(MG_FAKE_FLUIDSYNTH_NO_PRESSURE));
    }

    void settingsPersist() {
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        AudioBackendSettings a = AudioBackendSettings::load(s);
        QVERIFY(!a.configured());  // default: oscillator
        a.library = "C:/fs/libfluidsynth-3.dll";
        a.soundFont = "C:/sf/gm.sf2";
        a.gain = 0.8;
        a.save(s);
        QSettings s2(d.filePath("s.ini"), QSettings::IniFormat);
        auto b = AudioBackendSettings::load(s2);
        QCOMPARE(b.library, a.library);
        QCOMPARE(b.soundFont, a.soundFont);
        QCOMPARE(b.gain, 0.8);
        QVERIFY(b.configured());
        b.gain = 50;
        b.save(s2);
        QCOMPARE(AudioBackendSettings::load(s2).gain, 2.0);  // clamped
    }

    void everyFallbackCauseHasItsOwnReason() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString good = writeSf(d, "good.sf2");
        QString failing = writeSf(d, "failing.sf2", "FAILLOAD");
        QString unapproved = writeSf(d, "other.sf2", "different");
        auto info = exporter::inspectSoundFont(good.toStdString()).value();
        QVERIFY(recordSoundFontApproval(manifest, info, "MIT", "owner").ok());
        auto finfo = exporter::inspectSoundFont(failing.toStdString()).value();
        QVERIFY(recordSoundFontApproval(manifest, finfo, "MIT", "owner").ok());
        QFile bad(d.filePath("bad.sf2"));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write(QByteArray(64, 'z'));
        bad.close();
        QFile txt(d.filePath("notalib" + kLib));
        QVERIFY(txt.open(QIODevice::WriteOnly));
        txt.write("x");
        txt.close();

        struct Case { QString lib, sf, code; };
        const QList<Case> cases = {
            {"", "", "fluidsynth.not_configured"},
            {d.filePath("missing" + kLib), good, "fluidsynth.library_missing"},
            {d.filePath("notalib" + kLib), good, "fluidsynth.load_failed"},
            {MG_FAKE_FLUIDSYNTH_INCOMPLETE, good, "fluidsynth.entry_points_missing"},
            {MG_FAKE_FLUIDSYNTH_OLD, good, "fluidsynth.version_unsupported"},
            {MG_FAKE_FLUIDSYNTH_NO_PRESSURE, good, "fluidsynth.entry_points_missing"},  // MG-4125: announced, never silent
            {MG_FAKE_FLUIDSYNTH, d.filePath("absent.sf2"), "soundfont.missing"},
            {MG_FAKE_FLUIDSYNTH, d.filePath("bad.sf2"), "soundfont.invalid"},
            {MG_FAKE_FLUIDSYNTH, unapproved, "soundfont.unapproved"},
            {MG_FAKE_FLUIDSYNTH, failing, "soundfont.load_failed"},
        };
        QSet<QString> codes;
        for (const auto& c : cases) {
            AudioBackendSettings s;
            s.library = c.lib;
            s.soundFont = c.sf;
            auto r = resolveBackend(s, {manifest});
            QVERIFY2(!r.usingFluidSynth, qPrintable(c.code));
            QCOMPARE(r.code, c.code);
            QVERIFY(!r.reason.isEmpty());
            QCOMPARE(QString::fromStdString(r.backend->name()), QString(audio::kInstrumentSetId));
            codes.insert(r.code);
        }
        QCOMPARE(codes.size(), 9);  // SC-002
        // Unapproved reason names the fingerprint; the SoundFont is never loaded.
        AudioBackendSettings u;
        u.library = MG_FAKE_FLUIDSYNTH;
        u.soundFont = unapproved;
        QVERIFY(resolveBackend(u, {manifest}).reason.contains(sha(unapproved).left(12)));
    }

    void approvedSoundFontSelectsSampledBackend() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString good = writeSf(d, "good.sf2");
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = good;
        QCOMPARE(resolveBackend(s, {manifest}).code, QString("soundfont.unapproved"));  // no approval yet
        QVERIFY(!QFile::exists(manifest));                                                // nothing written implicitly
        auto info = exporter::inspectSoundFont(good.toStdString()).value();
        QCOMPARE(recordSoundFontApproval(manifest, info, "", "owner").error().code, std::string("soundfont.bad_entry"));
        QCOMPARE(recordSoundFontApproval(manifest, info, "MIT", "").error().code, std::string("soundfont.bad_entry"));
        QVERIFY(recordSoundFontApproval(manifest, info, "MIT", "owner").ok());
        QVERIFY(recordSoundFontApproval(manifest, info, "MIT", "owner").ok());  // idempotent
        QFile mf(manifest);
        QVERIFY(mf.open(QIODevice::ReadOnly));
        auto parsed = exporter::parseSoundFontManifest(mf.readAll().toStdString());
        QVERIFY(parsed.ok());
        QCOMPARE(parsed.value().size(), std::size_t(1));
        auto r = resolveBackend(s, {d.filePath("missing_soundfonts.json"), manifest});
        QVERIFY2(r.usingFluidSynth, qPrintable(r.reason));
        QCOMPARE(r.code, QString("fluidsynth.ok"));
        QCOMPARE(r.fluidVersion, QString("2.9.0-mgfake"));
        QCOMPARE(r.soundFontSha256, sha(good));
        QVERIFY(QString::fromStdString(r.backend->name()).startsWith("fluidsynth-2.9.0-mgfake/good.sf2#"));
        auto c = piece();
        auto buf = r.backend->render(c, {});
        QVERIFY(buf.ok());
        double peak = 0;
        for (float v : buf.value().samples) peak = std::max(peak, std::abs(double(v)));
        QVERIFY(peak > 0.001);
        // A changed file is no longer approved (a same-size swap that keeps the timestamp: revokeApprovalOnContentChange).
        writeSf(d, "good.sf2", "changed content");
        QCOMPARE(resolveBackend(s, {manifest}).code, QString("soundfont.unapproved"));
    }

    // MG-1347 (backlog.cap_0061.ac01): an approval follows the content. Each of 50 repetitions writes approved content A,
    // resolves it (approved), swaps in different content B of the same size, sets the modification time back to A's and
    // resolves again: unapproved, the oscillator plays, the reason names B's fingerprint and the manifest is untouched.
    // A settled unchanged file is read once and then reused.
    void revokeApprovalOnContentChange() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        const QString path = writeSf(d, "swap.sf2", "content-A");
        const QString shaA = sha(path);
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(path.toStdString()).value(), "MIT", "owner").ok());
        const QString shaB = sha(writeSf(d, "probe.sf2", "content-B"));
        QVERIFY(shaA != shaB);
        auto readAll = [](const QString& f) {
            QFile file(f);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QByteArray manifestBefore = readAll(manifest);
        auto setModified = [](const QString& f, const QDateTime& t) {
            QFile file(f);
            return file.open(QIODevice::ReadWrite) && file.setFileTime(t, QFileDevice::FileModificationTime);
        };
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = path;
        for (int i = 0; i < 50; ++i) {
            QVERIFY(!writeSf(d, "swap.sf2", "content-A").isEmpty());
            const QDateTime modified = QFileInfo(path).lastModified();
            const auto a = resolveBackend(s, {manifest});
            QVERIFY2(a.usingFluidSynth && a.code == "fluidsynth.ok", qPrintable(QString("repetition %1: %2").arg(i).arg(a.reason)));
            QCOMPARE(a.soundFontSha256, shaA);
            QVERIFY(!writeSf(d, "swap.sf2", "content-B").isEmpty());
            QVERIFY(setModified(path, modified));
            QCOMPARE(QFileInfo(path).size(), QFileInfo(d.filePath("probe.sf2")).size());
            QCOMPARE(QFileInfo(path).lastModified(), modified);
            const auto b = resolveBackend(s, {manifest});
            QVERIFY2(b.code == "soundfont.unapproved", qPrintable(QString("repetition %1: %2").arg(i).arg(b.code)));
            QVERIFY(!b.usingFluidSynth);
            QVERIFY(b.fellBack);  // announced, never silent
            QVERIFY(b.reason.contains(shaB.left(12)));
            QCOMPARE(QString::fromStdString(b.backend->name()), QString(audio::kInstrumentSetId));
        }
        QCOMPARE(readAll(manifest), manifestBefore);  // the revocation writes nothing
        // US2: a settled, unchanged approved file is read once, then its remembered fingerprint is reused.
        const QString settled = writeSf(d, "settled.sf2", "content-A");
        QVERIFY(setModified(settled, QDateTime::currentDateTime().addSecs(-10)));
        s.soundFont = settled;
        const std::int64_t reads = soundFontFingerprintReads();
        QCOMPARE(resolveBackend(s, {manifest}).code, QString("fluidsynth.ok"));
        QCOMPARE(soundFontFingerprintReads() - reads, std::int64_t(1));
        QCOMPARE(resolveBackend(s, {manifest}).code, QString("fluidsynth.ok"));
        QCOMPARE(soundFontFingerprintReads() - reads, std::int64_t(1));
    }

    void playbackUsesTheBackend() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString good = writeSf(d, "good.sf2");
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(good.toStdString()).value(), "MIT", "owner").ok());
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = good;
        auto r = resolveBackend(s, {manifest});
        QVERIFY(r.usingFluidSynth);
        PreviewPlayer p;
        QVERIFY(p.load(piece(), {}, r.backend.get()).ok());
        QVERIFY(p.duration() > 1.0);
        QVERIFY(p.load(piece(), {}, nullptr).ok());  // oscillator
    }

    // MG-4125: pressure is heard. The Studio's loader opens the substitute library (it scales a channel's or a key's voices
    // by (1 + value) / 128) with an approved SoundFont; one held C4 for two bars with pressure 0 at bar 2 plays bar 2 at
    // least 6 dB below bar 1 and below the same song without pressure. PF-1, today's player, skipped pressure: it plays the
    // song as if it had none, so bar 2 stays within 0.1 dB of bar 1 there, and the real render must differ from it.
    void pressureIsHeard() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString good = writeSf(d, "good.sf2");
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(good.toStdString()).value(), "MIT", "owner").ok());
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = good;
        const auto r = resolveBackend(s, {manifest});
        QVERIFY2(r.usingFluidSynth, qPrintable(r.reason));
        auto held = [](std::optional<ControlEvent> pressure) {
            Composition c;
            Track t;
            t.id = c.allocateId();
            t.name = "PAD";
            t.channel = 0;
            Note n;
            n.id = c.allocateId();
            n.duration = 3840;  // two bars
            n.pitch = 60;
            n.velocity = 100;
            t.notes.push_back(n);
            if (pressure) t.controls.push_back(*pressure);
            c.tracks.push_back(t);
            return c;
        };
        audio::RenderOptions opt;
        opt.limiter = false;
        auto bars = [&](const Composition& c) {  // RMS in dB of bar 1 and bar 2, each after its first 10 ms (left channel)
            const auto buf = r.backend->render(c, opt);
            if (!buf.ok()) return std::pair<double, double>{0, 0};
            const auto& x = buf.value().samples;
            auto at = [&](Tick tick) { return static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(tick) * opt.sampleRate)); };
            auto rms = [&](std::size_t from, std::size_t to) {
                double sum = 0;
                std::size_t count = 0;
                for (std::size_t i = from; i < to && i * 2 < x.size(); ++i, ++count) sum += double(x[i * 2]) * x[i * 2];
                return count ? 10.0 * std::log10(sum / double(count) + 1e-30) : -300.0;
            };
            const std::size_t skip = static_cast<std::size_t>(opt.sampleRate / 100);
            return std::pair<double, double>{rms(at(0) + skip, at(1920)), rms(at(1920) + skip, at(3840))};
        };
        const auto none = bars(held(std::nullopt));
        const auto planted = none;  // PF-1: the pressure event skipped, as today
        const auto channel = bars(held(ControlEvent{1920, ControlType::ChannelPressure, 0, 0}));
        const auto key = bars(held(ControlEvent{1920, ControlType::PolyPressure, 60, 0}));
        const auto otherKey = bars(held(ControlEvent{1920, ControlType::PolyPressure, 64, 0}));
        QVERIFY2(none.first > -200, "the held note sounds");
        for (const auto& [label, got] : {std::pair{"channel pressure", channel}, std::pair{"key pressure", key}}) {
            QVERIFY2(got.second <= got.first - 6.0, qPrintable(QString("%1: bar 2 %2 dB, bar 1 %3 dB").arg(QString::fromLatin1(label)).arg(got.second).arg(got.first)));
            QVERIFY2(got.second <= none.second - 6.0, qPrintable(QString("%1: bar 2 %2 dB, without pressure %3 dB").arg(QString::fromLatin1(label)).arg(got.second).arg(none.second)));
            QVERIFY(std::abs(got.first - none.first) < 0.1);  // bar 1 is as before
        }
        QVERIFY(std::abs(planted.second - planted.first) < 0.1);  // the planted player: no change, which the checks above reject
        QVERIFY(!(planted.second <= planted.first - 6.0));
        QVERIFY(std::abs(otherKey.second - none.second) < 0.1);  // key pressure on a key that is not held changes nothing
    }

    // ---------------- MG-514 instrument source selector ----------------
    void instrumentSourcePersists() {
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        QCOMPARE(AudioBackendSettings::load(s).source, exporter::InstrumentSource::Automatic);  // default = MG-294 behaviour
        AudioBackendSettings a;
        a.source = exporter::InstrumentSource::Oscillator;
        a.save(s);
        QSettings s2(d.filePath("s.ini"), QSettings::IniFormat);
        QCOMPARE(AudioBackendSettings::load(s2).source, exporter::InstrumentSource::Oscillator);
        QCOMPARE(s2.value("audio/instrumentSource").toString(), QString("oscillator"));
        s2.setValue("audio/instrumentSource", "cloud-synth");  // unknown value: automatic
        QCOMPARE(AudioBackendSettings::load(s2).source, exporter::InstrumentSource::Automatic);
    }

    void oscillatorChoiceLoadsNoLibrary() {  // SC-002
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString good = writeSf(d, "good.sf2");
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(good.toStdString()).value(), "MIT", "owner").ok());
        const bool loadedBefore = moduleLoaded(MG_FAKE_FLUIDSYNTH);
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = good;
        s.source = exporter::InstrumentSource::Oscillator;
        auto r = resolveBackend(s, {manifest});
        QVERIFY(!r.usingFluidSynth);
        QVERIFY(!r.fellBack);
        QCOMPARE(r.code, QString("instrument.oscillator_selected"));
        QVERIFY(r.fluidVersion.isEmpty());
        QCOMPARE(QString::fromStdString(r.backend->name()), QString(audio::kInstrumentSetId));
        if (!loadedBefore) QVERIFY(!moduleLoaded(MG_FAKE_FLUIDSYNTH));  // never loaded for the oscillator
        QVERIFY(r.banner.contains("oscillator", Qt::CaseInsensitive));
        // Same configuration, FluidSynth requested: the substitute library is used.
        s.source = exporter::InstrumentSource::FluidSynth;
        auto f = resolveBackend(s, {manifest});
        QVERIFY(f.usingFluidSynth);
        QVERIFY(!f.fellBack);
        QCOMPARE(f.soundFontLicense, QString("MIT"));
        QCOMPARE(f.soundFontApprover, QString("owner"));
    }

    void explicitFluidSynthFallsBackVisibly() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QString other = writeSf(d, "other.sf2", "unapproved");
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = other;
        s.source = exporter::InstrumentSource::FluidSynth;
        auto r = resolveBackend(s, {manifest});
        QVERIFY(!r.usingFluidSynth);
        QVERIFY(r.fellBack);
        QCOMPARE(r.code, QString("soundfont.unapproved"));
        QVERIFY(r.banner.contains("cannot be used"));
        QVERIFY(r.banner.contains("not approved"));
        QCOMPARE(QString::fromStdString(r.backend->name()), QString(audio::kInstrumentSetId));  // playback still works
        // Automatic with nothing configured: neutral, not a fallback warning.
        AudioBackendSettings none;
        auto n = resolveBackend(none, {manifest});
        QVERIFY(!n.fellBack);
        QCOMPARE(n.code, QString("fluidsynth.not_configured"));
        // Automatic with a configuration that cannot be used: a visible fallback.
        s.source = exporter::InstrumentSource::Automatic;
        QVERIFY(resolveBackend(s, {manifest}).fellBack);
    }

    void approvedListComesFromManifests() {
        QTemporaryDir d;
        const QString manifest = d.filePath("soundfonts.json");
        QVERIFY(approvedSoundFonts({manifest}).empty());  // missing manifest: nothing approved
        QString good = writeSf(d, "good.sf2");
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(good.toStdString()).value(), "CC-BY-4.0", "owner").ok());
        const auto list = approvedSoundFonts({d.filePath("missing_soundfonts.json"), manifest, manifest});
        QCOMPARE(list.size(), std::size_t(1));  // listed once even when two manifests repeat it
        QCOMPARE(QString::fromStdString(list[0].license), QString("CC-BY-4.0"));
        QCOMPARE(QString::fromStdString(list[0].sha256), sha(good));
    }

    // MG-1429 (qt.fluidsynth.non_ascii_soundfont_path): an approved SoundFont in a folder named "Klänge" loads and plays
    // through the substitute library, whose sfload opens the path with fopen (the ANSI code page on Windows, like an
    // older FluidSynth build). When no spelling loads, the diagnostic names the encoding cause; a missing file and an ASCII
    // refusal keep their own codes and never mention encoding.
    void nonAsciiSoundFontPath() {
        QTemporaryDir d;
        const QString folder = QString::fromUtf16(u"Kl\u00e4nge");
        QVERIFY(QDir(d.path()).mkpath(folder));
        const QString manifest = d.filePath("soundfonts.json");
        const QString sf = writeSf(d, folder + "/piano.sf2");
        QVERIFY(!sf.isEmpty());
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(sf.toStdString()).value(), "MIT", "owner").ok());

        // Spellings: the path as given first, no duplicates, every extra spelling is lossless (ASCII or code page).
        const auto spellings = soundFontPathSpellings(sf);
        QVERIFY(!spellings.empty());
        QCOMPARE(spellings[0].label, QString("as given"));
        QCOMPARE(spellings[0].bytes, QDir::toNativeSeparators(sf).toStdString());
        for (std::size_t i = 0; i < spellings.size(); ++i)
            for (std::size_t j = i + 1; j < spellings.size(); ++j) QVERIFY(spellings[i].bytes != spellings[j].bytes);
#if !defined(_WIN32)
        QCOMPARE(spellings.size(), std::size_t(1));  // Linux and macOS: the path as given only
#endif

        // US1: the preview backend is the SoundFont backend and the renderer loads a working spelling (FR-001..003).
        AudioBackendSettings s;
        s.library = MG_FAKE_FLUIDSYNTH;
        s.soundFont = sf;
        auto r = resolveBackend(s, {manifest});
        QVERIFY2(r.usingFluidSynth, qPrintable(r.code + ": " + r.reason));
        QCOMPARE(r.code, QString("fluidsynth.ok"));
        auto buf = r.backend->render(piece(), {});
        QVERIFY2(buf.ok(), buf.ok() ? "" : buf.error().message.c_str());
        double peak = 0;
        for (float v : buf.value().samples) peak = std::max(peak, std::abs(double(v)));
        QVERIFY(peak > 0.001);
        // FR-008: a non-default spelling is named in the reason.
        bool viaOther = r.reason.contains("loaded through the");
        if (viaOther) QVERIFY(r.reason.contains("short path") || r.reason.contains("system code page"));

        // The in-process mock records exactly which spelling the library received.
        mgtest::resetMock();
        auto api = mgtest::mockApi();
        mgtest::mockState().refuseNonAscii = true;
        auto chosen = chooseSoundFontSpelling(*api, sf, spellings);
        if (chosen) {  // only a lossless ASCII spelling can pass this mock
            QVERIFY(chosen.value().label != QString("as given"));
            QCOMPARE(mgtest::mockState().sfloaded.back(), chosen.value().bytes);
        }

        // US2 encoding fixture: no spelling loads -> soundfont.path_encoding naming the file and the character.
        auto enc = chooseSoundFontSpelling(*api, sf, {spellings[0]});
        QVERIFY(!enc);
        QCOMPARE(enc.error().code, std::string("soundfont.path_encoding"));
        const QString encMsg = QString::fromStdString(enc.error().message);
        QVERIFY2(encMsg.contains("piano.sf2") && encMsg.contains(QString::fromUtf16(u"'\u00e4'")) && encMsg.contains("plain letters"),
                 qPrintable(encMsg));
        QVERIFY(!encMsg.contains("could not load the SoundFont"));  // not the generic message
        mgtest::resetMock();

        // Missing file under a non-ASCII folder: soundfont.missing, no encoding wording.
        AudioBackendSettings missing = s;
        missing.soundFont = d.filePath(folder + "/absent.sf2");
        auto m = resolveBackend(missing, {manifest});
        QVERIFY(!m.usingFluidSynth);
        QCOMPARE(m.code, QString("soundfont.missing"));
        QVERIFY(!m.reason.contains("non-ASCII"));

        // ASCII path that the library refuses: soundfont.load_failed, no encoding wording (not an unconditional message).
        const QString bad = writeSf(d, "plain.sf2", "FAILLOAD");
        QVERIFY(recordSoundFontApproval(manifest, exporter::inspectSoundFont(bad.toStdString()).value(), "MIT", "owner").ok());
        AudioBackendSettings ascii = s;
        ascii.soundFont = bad;
        auto a = resolveBackend(ascii, {manifest});
        QVERIFY(!a.usingFluidSynth);
        QCOMPARE(a.code, QString("soundfont.load_failed"));
        QVERIFY(!a.reason.contains("non-ASCII"));
    }
};

MG_QTEST_GUILESS_MAIN(test_fluidsynth_loader, TestFluidSynthLoader)
#include "test_fluidsynth_loader.moc"
