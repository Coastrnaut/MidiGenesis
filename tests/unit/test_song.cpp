// MG-060 genre presets and the song engine; includes the five-minute reference fixture specification.
#include "mg_test_main.h"
#include <QtTest>

#include <set>

#include "midigenesis/core/validate.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::gen;

class TestSong : public QObject {
    Q_OBJECT
private slots:
    void tenOriginalPresets() {
        std::set<std::string> want = {"progressive_trance", "techno", "ambient", "synthwave", "classical", "cinematic", "jazz", "progressive_rock", "piano_solo", "experimental"};
        std::set<std::string> have;
        for (const auto& p : genrePresets()) {
            have.insert(p.id);
            QVERIFY(p.tempoMin <= p.tempoDefault && p.tempoDefault <= p.tempoMax);
            QVERIFY(p.tempoMin >= 40 && p.tempoMax <= 200);
            QVERIFY(!p.roles.empty());
            QVERIFY(p.styleTargets.size() >= 3);
            for (const auto& r : p.roles) QVERIFY2(GeneratorRegistry::builtin().contains(r.strategy), (p.id + ": " + r.strategy).c_str());
            QVERIFY(formTemplate(p.form).ok());
        }
        QCOMPARE(have, want);
        QVERIFY(!findPreset("artist_x_style").ok());
    }
    void everyPresetGeneratesValidMidi() {
        for (const auto& p : genrePresets()) {
            ComposeRequest req;
            req.preset = p.id;
            req.seed = 11;
            req.title = p.name;
            auto c = composeSong(req);
            QVERIFY2(c.ok(), (p.id + ": " + (c.ok() ? "" : c.error().message)).c_str());
            auto diags = validateComposition(c.value());
            QVERIFY2(!hasErrors(diags), (p.id + "\n" + formatDiagnostics(diags)).c_str());
            QCOMPARE(c.value().tracks.size(), p.roles.size());
            for (const auto& t : c.value().tracks) QVERIFY2(!t.notes.empty(), (p.id + "/" + t.name).c_str());
            double bpm = c.value().timeMap.bpmAt(0);
            QVERIFY(bpm >= p.tempoMin - 0.01 && bpm <= p.tempoMax + 0.01);
            auto bytes = midi::writeSmf(midi::compositionToSmf(c.value()));
            auto back = midi::readSmf(bytes);
            QVERIFY(back.ok());
            midi::ImportReport rep;
            auto imported = midi::smfToComposition(back.value(), rep);
            QVERIFY(imported.ok());
            std::size_t notesIn = 0, notesOut = 0;
            for (auto& t : c.value().tracks) notesIn += t.notes.size();
            for (auto& t : imported.value().tracks) notesOut += t.notes.size();
            QCOMPARE(notesOut, notesIn);
        }
    }
    void deterministicForSeed() {
        ComposeRequest req; req.preset = "synthwave"; req.seed = 5;
        auto a = midi::writeSmf(midi::compositionToSmf(composeSong(req).value()));
        auto b = midi::writeSmf(midi::compositionToSmf(composeSong(req).value()));
        QCOMPARE(a, b);
        req.seed = 6;
        QVERIFY(midi::writeSmf(midi::compositionToSmf(composeSong(req).value())) != a);
    }
    void referenceFiveMinuteFixtureSpec() {
        // AutoCreator fixture: 5 min, 128 BPM, D minor, 4/4, 160 bars, 16+32+32+16+48+16, seven roles.
        ComposeRequest req;
        req.preset = "progressive_trance";
        req.tempo = 128;
        req.key = KeySignature{2, "minor"};
        req.seed = 2026;
        req.roles = {TrackRole::Drums, TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Strings, TrackRole::Pad, TrackRole::Arpeggio};
        // MG-3844: the AutoCreator reference fixture keeps the earlier theme route (theme also in the quiet breakdown), as
        // the frozen metric baselines of the same song do; with the new default the lead states the theme in 2 sections.
        req.themeBelowEntryEnergy = true;
        ComposeReport rep;
        auto c = composeSong(req, &rep);
        QVERIFY(c.ok());
        const auto& comp = c.value();
        QCOMPARE(comp.totalBars(), 160);
        std::vector<int> bars; for (auto& s : comp.sections) bars.push_back(s.bars);
        QCOMPARE(bars, (std::vector<int>{16, 32, 32, 16, 48, 16}));
        QVERIFY(std::abs(comp.timeMap.tickToSeconds(comp.timeMap.barToTick(160)) - 300.0) < 1e-3);
        QCOMPARE(comp.endTick(), comp.timeMap.barToTick(160));
        QCOMPARE(comp.tracks.size(), std::size_t(7));
        std::set<TrackRole> roles; for (auto& t : comp.tracks) roles.insert(t.role);
        QCOMPARE(roles.size(), std::size_t(7));
        QCOMPARE(comp.findTrackByRole(TrackRole::Drums)->channel, kPercussionChannel);
        // motif recurrence: the main theme appears in at least three distinct sections
        QVERIFY(!comp.motifs.empty());
        const std::string themeId = comp.motifs.front().id;
        std::set<std::string> sectionsWithTheme;
        for (auto& t : comp.tracks)
            for (auto& n : t.notes)
                if (n.motifId == themeId)
                    for (auto& s : comp.sections)
                        if (n.start >= comp.timeMap.barToTick(s.startBar) && n.start < comp.timeMap.barToTick(s.startBar + s.bars)) sectionsWithTheme.insert(s.label);
        QVERIFY2(sectionsWithTheme.size() >= 3, std::to_string(sectionsWithTheme.size()).c_str());
        // evolving energy: total note density in the climax exceeds the intro and the breakdown
        auto density = [&](const char* label) {
            double d = 0;
            for (auto& s : comp.sections) if (s.label == label) for (auto& t : comp.tracks) d += sectionDensity(comp, t, s);
            return d;
        };
        QVERIFY(density("climax") > density("intro"));
        QVERIFY(density("climax") > density("breakdown"));
        // harmony covers the whole song and ends on the tonic
        QVERIFY(!comp.chords.empty());
        QCOMPARE(comp.chords.back().root, 2);
        QCOMPARE(comp.chords.back().start + comp.chords.back().duration, comp.timeMap.barToTick(160));
        QVERIFY(!rep.engines.empty());
        QVERIFY(!hasErrors(validateComposition(comp)));
    }
    void shortSectionsRelaxCadenceWithoutCrashing() {
        // Regression: a cadence that cannot fit a short section is relaxed (and reported) instead of throwing.
        gen::ComposeRequest r; r.preset = "ambient"; r.form = "emerge:3,drift:5,bloom:1,dissolve:3"; r.seed = 3;
        ComposeReport rep;
        auto c = composeSong(r, &rep);
        QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
        QCOMPARE(c.value().totalBars(), 12);
        QVERIFY(!hasErrors(validateComposition(c.value())));
    }
    void requestValidation() {
        ComposeRequest bad; bad.preset = "nope";
        QVERIFY(!composeSong(bad).ok());
        ComposeRequest tempo; tempo.tempo = 400;
        QVERIFY(!composeSong(tempo).ok());
        ComposeRequest form; form.form = "intro:0";
        QVERIFY(!composeSong(form).ok());
        ComposeRequest strat; strat.strategyOverride[TrackRole::Lead] = "missing_strategy";
        QVERIFY(!composeSong(strat).ok());
        ComposeRequest roles; roles.preset = "piano_solo"; roles.roles = {TrackRole::Brass};
        QVERIFY(!composeSong(roles).ok());  // role not offered by preset
        ComposeRequest custom; custom.form = "intro:4,theme:8,outro:4"; custom.meterNumerator = 3; custom.meterDenominator = 4;
        auto c = composeSong(custom);
        QVERIFY(c.ok());
        QCOMPARE(c.value().totalBars(), 16);
        QCOMPARE(c.value().timeMap.ticksPerBar(0), Tick(1440));
    }
};

MG_QTEST_GUILESS_MAIN(test_song, TestSong)
#include "test_song.moc"
