// MG-294 sampled backend in the core, tested with an in-process mock entry-point table (no FluidSynth needed):
// symbol binding, SoundFont inspection and approval, rendering (program/bank per channel, mute/solo, balanced
// note on/off, duration, errors), instrument identity (preview == full render for every track, both backends)
// and the deterministic preview builder. Oracles: hand-written expectations and the MG-097 schedule().
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>

#include "../core_standalone/fluid_mock.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;

namespace {
gen::ComposeRequest req(std::uint64_t seed = 21) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2,verse:2";
    r.seed = seed;
    return r;
}
std::string writeFile(const QTemporaryDir& d, const char* name, const std::string& bytes) {
    std::string p = d.filePath(name).toStdString();
    std::ofstream(p, std::ios::binary) << bytes;
    return p;
}
std::string fakeSf2(std::size_t payload = 64) {
    std::string s = "RIFF";
    std::uint32_t n = static_cast<std::uint32_t>(4 + payload);
    s.append(reinterpret_cast<const char*>(&n), 4);
    s += "sfbk";
    s.append(payload, 'x');
    return s;
}
double peak(const audio::Buffer& b) {
    double p = 0;
    for (float v : b.samples) p = std::max(p, std::abs(double(v)));
    return p;
}
FluidSynthConfig cfg(const std::string& sf = "C:/sf/test.sf2") {
    FluidSynthConfig c;
    c.libraryPath = "C:/fs/libfluidsynth-3.dll";
    c.soundFontPath = sf;
    return c;
}
const std::string kSha(64, 'a');
}  // namespace

class TestFluidSynthBackend : public QObject {
    Q_OBJECT
private slots:
    void init() { mgtest::resetMock(); }

    void bindingReportsMissingEntryPoints() {
        auto full = mgtest::mockApi();
        QVERIFY(full->missing().empty());
        auto partial = mgtest::mockApi("fluid_synth_write_float");
        QCOMPARE(partial->missing().size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(partial->missing()[0]), QString("fluid_synth_write_float"));
        FluidApi none;
        QCOMPARE(none.missing().size(), requiredFluidSymbols().size());
        QVERIFY(requiredFluidSymbols().size() >= 15);
    }

    void versionParsing() {
        QCOMPARE(fluidMajorVersion("2.6.3"), 2);
        QCOMPARE(fluidMajorVersion("10.0"), 10);
        QCOMPARE(fluidMajorVersion("1.1.11"), 1);
        QCOMPARE(fluidMajorVersion("abc"), -1);
        QCOMPARE(fluidMajorVersion(""), -1);
    }

    void soundFontInspection() {
        QTemporaryDir d;
        auto missing = inspectSoundFont(d.filePath("none.sf2").toStdString());
        QVERIFY(!missing.ok());
        QCOMPARE(QString::fromStdString(missing.error().code), QString("soundfont.missing"));
        auto notRiff = inspectSoundFont(writeFile(d, "bad.sf2", std::string(100, 'z')));
        QCOMPARE(QString::fromStdString(notRiff.error().code), QString("soundfont.invalid"));
        auto tiny = inspectSoundFont(writeFile(d, "tiny.sf2", "RIFF"));
        QCOMPARE(QString::fromStdString(tiny.error().code), QString("soundfont.invalid"));
        auto dir = inspectSoundFont(d.path().toStdString());
        QCOMPARE(QString::fromStdString(dir.error().code), QString("soundfont.invalid"));
        std::string bytes = fakeSf2();
        auto okInfo = inspectSoundFont(writeFile(d, "good.sf2", bytes));
        QVERIFY(okInfo.ok());
        QCOMPARE(okInfo.value().bytes, std::uint64_t(bytes.size()));
        QCOMPARE(QString::fromStdString(okInfo.value().sha256), QString::fromStdString(sha256Hex(bytes)));
        auto big = inspectSoundFont(writeFile(d, "big.sf2", fakeSf2(200)), 100);  // over the size bound
        QCOMPARE(QString::fromStdString(big.error().code), QString("soundfont.invalid"));
    }

    void approvalMatchesFingerprintOnly() {
        std::string sha = sha256Hex(std::string("x"));
        std::vector<SoundFontEntry> m = {{"a", "a.sf2", "MIT", sha, false, "owner"},
                                         {"b", "b.sf2", "MIT", std::string(64, 'b'), true, "owner"}};
        QVERIFY(findApproval(m, sha) == nullptr);  // present but not approved
        m[0].approved = true;
        std::string upper = sha;
        std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char ch) { return char(std::toupper(ch)); });
        QVERIFY(findApproval(m, upper) == &m[0]);
        QVERIFY(findApproval(m, std::string(64, 'c')) == nullptr);
        QVERIFY(findApproval({}, sha) == nullptr);
    }

    void rendersThroughTheTable() {
        auto c = gen::composeSong(req()).value();
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        QVERIFY(b.available());
        QVERIFY(QString::fromStdString(b.name()).startsWith("fluidsynth-2.6.3-mock/test.sf2#aaaaaaaaaaaa"));
        audio::RenderOptions opt;
        auto buf = b.render(c, opt);
        QVERIFY2(buf.ok(), buf.ok() ? "" : buf.error().message.c_str());
        double expected = c.timeMap.tickToSeconds(c.endTick()) + opt.tailSeconds;
        QVERIFY(std::abs(buf.value().seconds() - expected) < 0.001);
        QCOMPARE(buf.value().channels, 2);
        QVERIFY(peak(buf.value()) > 0.001);
        auto& s = mgtest::mockState();
        QCOMPARE(s.num["synth.sample-rate"], 44100.0);
        QCOMPARE(s.ints["synth.reverb.active"], 0);
        QCOMPARE(s.ints["synth.chorus.active"], 0);
        QCOMPARE(s.ints["synth.cpu-cores"], 1);
        QCOMPARE(s.sfloaded.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(s.sfloaded[0]), QString("C:/sf/test.sf2"));
        for (const auto& t : c.tracks)
            QVERIFY(std::find(s.programs.begin(), s.programs.end(), std::make_pair(t.channel, t.program)) != s.programs.end());
        std::size_t notes = 0;
        for (const auto& t : c.tracks) notes += t.notes.size();
        QCOMPARE(std::size_t(s.noteOns), notes);
        QCOMPARE(std::size_t(s.noteOffs), notes);  // every on has an off
        QVERIFY(s.sounding.empty());
        QCOMPARE(s.liveSynths, 0);  // synth and settings released
        QCOMPARE(s.liveSettings, 0);
    }

    void respectsMuteAndSolo() {
        auto c = gen::composeSong(req()).value();
        QVERIFY(c.tracks.size() >= 2);
        c.tracks[0].muted = true;
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        QVERIFY(b.render(c, {}).ok());
        std::size_t expected = 0;
        for (std::size_t i = 1; i < c.tracks.size(); ++i) expected += c.tracks[i].notes.size();
        QCOMPARE(std::size_t(mgtest::mockState().noteOns), expected);
        mgtest::resetMock();
        c.tracks[0].muted = false;
        c.tracks[1].solo = true;
        QVERIFY(b.render(c, {}).ok());
        QCOMPARE(std::size_t(mgtest::mockState().noteOns), c.tracks[1].notes.size());
        mgtest::resetMock();
        auto off = b.render(c, [] { audio::RenderOptions o; o.respectMute = false; return o; }());
        QVERIFY(off.ok());
        std::size_t all = 0;
        for (const auto& t : c.tracks) all += t.notes.size();
        QCOMPARE(std::size_t(mgtest::mockState().noteOns), all);
    }

    void renderErrors() {
        auto c = gen::composeSong(req()).value();
        FluidSynthBackend incomplete(mgtest::mockApi("fluid_synth_noteon"), cfg(), kSha);
        std::string why;
        QVERIFY(!incomplete.available(&why));
        QVERIFY(why.find("fluid_synth_noteon") != std::string::npos);
        QCOMPARE(QString::fromStdString(incomplete.render(c, {}).error().code), QString("fluidsynth.unavailable"));
        FluidSynthBackend nullApi(nullptr, cfg(), kSha);
        QVERIFY(!nullApi.available());
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        mgtest::mockState().failSfload = true;
        QCOMPARE(QString::fromStdString(b.render(c, {}).error().code), QString("soundfont.load_failed"));
        QCOMPARE(mgtest::mockState().liveSynths, 0);
        mgtest::resetMock();
        mgtest::mockState().failSynth = true;
        QCOMPARE(QString::fromStdString(b.render(c, {}).error().code), QString("fluidsynth.synth_failed"));
        QCOMPARE(mgtest::mockState().liveSettings, 0);
        mgtest::resetMock();
        audio::RenderOptions bad;
        bad.sampleRate = 100;
        QCOMPARE(QString::fromStdString(b.render(c, bad).error().code), QString("audio.bad_rate"));
        audio::RenderOptions shortMax;
        shortMax.maxSeconds = 1.0;
        QCOMPARE(QString::fromStdString(b.render(c, shortMax).error().code), QString("audio.too_long"));
    }

    void wavReportNamesInstrumentSet() {
        auto c = gen::composeSong(req()).value();
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        QTemporaryDir d;
        auto rep = renderWav(c, d.filePath("x.wav").toStdString(), {}, &b);
        QVERIFY(rep.ok());
        QCOMPARE(QString::fromStdString(rep.value().instrumentSet), QString::fromStdString(b.name()));
        auto info = audio::parseWav(midi::readFileBytes(rep.value().path, 256u << 20).value());
        QVERIFY(info.ok());
        QVERIFY(rep.value().peakDbfs > -60.0);
    }

    void identityAndSameInstrument() {
        auto c = gen::composeSong(req()).value();
        OscillatorBackend osc;
        FluidSynthBackend fl(mgtest::mockApi(), cfg(), kSha);
        int mismatches = 0;
        for (const auto& t : c.tracks) {
            for (const SynthBackend* b : {static_cast<const SynthBackend*>(&osc), static_cast<const SynthBackend*>(&fl)}) {
                for (PreviewMode mode : {PreviewMode::Phrase, PreviewMode::Excerpt}) {
                    PreviewRequest r;
                    r.trackId = t.id;
                    r.mode = mode;
                    auto p = makeInstrumentPreview(c, r);
                    QVERIFY(p.ok());
                    QCOMPARE(p.value().tracks.size(), std::size_t(1));
                    if (!(instrumentIdentity(*b, p.value().tracks[0]) == instrumentIdentity(*b, t))) ++mismatches;
                }
            }
            auto id = instrumentIdentity(fl, t);
            QCOMPARE(id.bank, t.channel == 9 ? 128 : 0);
            QCOMPARE(id.program, t.program);
            QVERIFY(QString::fromStdString(id.str()).contains("|ch" + QString::number(t.channel) + "|"));
        }
        QCOMPARE(mismatches, 0);  // SC-003
    }

    void previewIsDeterministicAndInRegister() {
        auto c = gen::composeSong(req()).value();
        const Track* melodic = nullptr;
        const Track* drums = nullptr;
        for (const auto& t : c.tracks) {
            if (t.channel == 9 && !drums) drums = &t;
            if (t.channel != 9 && !t.notes.empty() && !melodic) melodic = &t;
        }
        QVERIFY(melodic);
        PreviewRequest r;
        r.trackId = melodic->id;
        auto a = makeInstrumentPreview(c, r).value();
        auto b = makeInstrumentPreview(c, r).value();
        QCOMPARE(toJson(a).dump(), toJson(b).dump());
        const Track& pt = a.tracks[0];
        QVERIFY(pt.notes.size() >= 5);
        std::vector<int> pitches;
        for (const auto& n : melodic->notes) pitches.push_back(n.pitch);
        std::sort(pitches.begin(), pitches.end());
        for (const auto& n : pt.notes) {
            QVERIFY(std::abs(n.pitch - pitches[pitches.size() / 2]) <= 19);
            QCOMPARE(n.velocity, 90);
        }
        QVERIFY(!pt.muted && !pt.solo);
        QVERIFY(a.timeMap.tickToSeconds(a.endTick()) < 6.0);
        if (drums && !drums->notes.empty()) {
            PreviewRequest dr;
            dr.trackId = drums->id;
            auto dp = makeInstrumentPreview(c, dr).value();
            std::set<int> used;
            for (const auto& n : drums->notes) used.insert(n.pitch);
            QCOMPARE(dp.tracks[0].channel, 9);
            for (const auto& n : dp.tracks[0].notes) QVERIFY(used.count(n.pitch));
        }
        PreviewRequest ex;
        ex.trackId = melodic->id;
        ex.mode = PreviewMode::Excerpt;
        auto e = makeInstrumentPreview(c, ex).value();
        Tick limit = c.timeMap.barToTick(4);
        for (const auto& n : e.tracks[0].notes) QVERIFY(n.end() <= limit);
    }

    void previewOverridesAndErrors() {
        auto c = gen::composeSong(req()).value();
        PreviewRequest r;
        r.trackId = c.tracks[0].id;
        r.programOverride = 41;
        auto p = makeInstrumentPreview(c, r).value();
        QCOMPARE(p.tracks[0].program, 41);
        OscillatorBackend osc;
        QCOMPARE(instrumentIdentity(osc, p.tracks[0]).program, 41);
        r.programOverride = 128;
        QCOMPARE(QString::fromStdString(makeInstrumentPreview(c, r).error().code), QString("preview.bad_program"));
        r.programOverride = -1;
        r.trackId = 999999;
        QCOMPARE(QString::fromStdString(makeInstrumentPreview(c, r).error().code), QString("preview.no_track"));
        Composition empty;
        empty.timeMap.setTempo(0, 120);
        Track t;
        t.id = empty.allocateId();
        t.role = TrackRole::Bass;
        t.channel = 1;
        t.program = 33;
        empty.tracks.push_back(t);
        PreviewRequest er;
        er.trackId = t.id;
        er.mode = PreviewMode::Excerpt;  // no notes: falls back to the phrase in the role register
        auto ep = makeInstrumentPreview(empty, er).value();
        QVERIFY(!ep.tracks[0].notes.empty());
        for (const auto& n : ep.tracks[0].notes) QVERIFY(n.pitch >= 28 && n.pitch <= 60);
    }

    void channelConflictsAreReported() {
        auto c = gen::composeSong(req()).value();
        for (std::size_t i = 0; i < c.tracks.size(); ++i) c.tracks[i].channel = int(i < 9 ? i : i + 1);
        QVERIFY(channelProgramConflicts(c).empty());  // one track per channel
        QVERIFY(c.tracks.size() >= 2);
        c.tracks[1].channel = c.tracks[0].channel;
        c.tracks[1].program = (c.tracks[0].program + 1) % 128;
        auto conflicts = channelProgramConflicts(c);
        QCOMPARE(conflicts.size(), std::size_t(1));
        QCOMPARE(conflicts[0].channel, c.tracks[0].channel);
        QCOMPARE(conflicts[0].tracks.size(), std::size_t(2));
        c.tracks[1].program = c.tracks[0].program;  // same program on a shared channel is fine
        QVERIFY(channelProgramConflicts(c).empty());
    }

    // MG-3544: a made-up song; every track plays one bar.
    static Composition layered(int pitched, int drums) {
        Composition c;
        for (int i = 0; i < pitched + drums; ++i) {
            Track t;
            t.id = c.allocateId();
            t.name = "Layer " + std::to_string(i + 1);
            t.role = i < pitched ? TrackRole::Lead : TrackRole::Drums;
            t.channel = i < pitched ? (i % 15 < 9 ? i % 15 : i % 15 + 1) : 9;
            t.program = i < pitched ? i + 1 : (i - pitched) * 8;
            Note n;
            n.id = c.allocateId();
            n.duration = 1920;
            n.pitch = 40 + i;
            t.notes.push_back(n);
            c.tracks.push_back(t);
        }
        return c;
    }

    void everyTrackHasItsOwnSound() {
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        auto buf = b.render(layered(24, 2), {});
        QVERIFY(buf.ok());
        const auto& s = mgtest::mockState();
        QCOMPARE(s.sfloaded.size(), std::size_t(2));  // two synthesizers are enough
        QCOMPARE(s.programs.size(), std::size_t(26));
        // Without the seats nine channels would get two programs on one synthesizer. The recorded table does not tell the two
        // synthesizers apart, so a program change on a channel may come twice, but the drum programs stay on the drum channel.
        for (const auto& [channel, program] : s.programs) QCOMPARE(channel == 9, program == 0 || (program == 8 && channel == 9));
        QCOMPARE(s.noteOns, 26);
        QCOMPARE(s.noteOffs, 26);
        QCOMPARE(s.liveSynths, 0);
        QVERIFY(peak(buf.value()) < 1.0);
    }

    void songsOfTodayKeepTheirSamples() {
        auto c = layered(15, 1);
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        QVERIFY(b.render(c, {}).ok());
        QCOMPARE(mgtest::mockState().sfloaded.size(), std::size_t(1));
        for (const auto& t : c.tracks)
            QVERIFY(std::find(mgtest::mockState().programs.begin(), mgtest::mockState().programs.end(), std::make_pair(t.channel, t.program)) !=
                    mgtest::mockState().programs.end());
        // Two hands with one program and one pedal stay together; a pedal for each hand, or another program, separates them.
        const auto channels = [](bool secondPedal, int program) {
            mgtest::resetMock();
            auto hands = layered(2, 0);
            hands.tracks[0].channel = hands.tracks[1].channel = 0;
            hands.tracks[0].program = 1;
            hands.tracks[1].program = program;
            ControlEvent pedal;
            pedal.type = ControlType::ControlChange;
            pedal.a = 64;
            pedal.b = 127;
            hands.tracks[0].controls.push_back(pedal);
            if (secondPedal) hands.tracks[1].controls.push_back(pedal);
            FluidSynthBackend player(mgtest::mockApi(), cfg(), kSha);
            return player.render(hands, {}).ok() ? mgtest::mockState().channelsWithNotes.size() : std::size_t(0);
        };
        QCOMPARE(channels(false, 1), std::size_t(1));
        QCOMPARE(channels(true, 1), std::size_t(2));
        QCOMPARE(channels(false, 5), std::size_t(2));
    }

    void sharedChannelsAreSaid() {
        auto c = layered(24, 1);
        const std::string text = channelConflictText(c);
        QVERIFY(text.find("18 tracks") == 0 && text.find("'Layer 1' and 'Layer 16' on channel 1") != std::string::npos);
        QVERIFY(channelConflictText(layered(15, 1)).empty());
        for (std::size_t i = 15; i < 24; ++i) c.tracks[i].notes.clear();  // silent tracks do not count
        QVERIFY(channelConflictText(c).empty());

        QTemporaryDir dir;
        BundleOptions opt;
        opt.renderAudio = false;
        opt.format0Midi = true;
        const auto bundle = exportBundle(layered(24, 1), nullptr, dir.path().toStdString(), "layers", opt);
        QVERIFY(bundle.ok());
        QCOMPARE(bundle.value().notes.size(), std::size_t(1));
        QVERIFY(bundle.value().notes[0].find("full_composition_format0.mid: 18 tracks") == 0);
    }

    void historicalGateUnchanged() {
        auto none = chooseBackend({}, false);
        QCOMPARE(QString::fromStdString(none.backend->name()), QString(audio::kInstrumentSetId));
        QVERIFY(none.reason.find("fallback") != std::string::npos);
    }
};

MG_QTEST_GUILESS_MAIN(test_fluidsynth_backend, TestFluidSynthBackend)
#include "test_fluidsynth_backend.moc"
