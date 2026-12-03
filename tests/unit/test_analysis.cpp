// MG-077..MG-086 evaluation tests with synthetic contrast fixtures (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::analysis;

namespace {
Composition base(int bars = 8, int tonic = 0, const char* scale = "major") {
    Composition c;
    c.key = {tonic, scale};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, bars, 0.5, 0.5, false}};
    const char* prog[] = {"I", "IV", "V", "I"};
    for (int b = 0; b < bars; ++b) {
        auto ch = theory::romanToChord(prog[b % 4], c.key).value();
        c.chords.push_back({c.timeMap.barToTick(b), 1920, ch.symbol(), prog[b % 4], ch.root, ch.pitchClasses(), -1, false});
    }
    return c;
}
Track track(Composition& c, TrackRole r, int ch) { Track t; t.id = c.allocateId(); t.role = r; t.channel = ch; t.name = roleName(r); return t; }
void add(Composition& c, Track& t, Tick s, Tick d, int p, int v = 90) { t.notes.push_back({c.allocateId(), s, d, p, v}); }
double val(const std::vector<MetricResult>& m, const char* id) { auto r = findMetric(m, id); return r && !r->unknown ? r->value : -1; }
}  // namespace

class TestAnalysis : public QObject {
    Q_OBJECT
private slots:
    // MG-077
    void hardGateRules() {
        auto c = base();
        Track lead = track(c, TrackRole::Lead, 0);
        for (int i = 0; i < 16; ++i) add(c, lead, i * 960, 900, 72);
        c.tracks.push_back(lead);
        GateConfig cfg; cfg.requiredRoles = {TrackRole::Lead}; cfg.exactBars = 8;
        QVERIFY(hardGate(c, cfg).passed);
        cfg.requiredRoles.push_back(TrackRole::Bass);
        auto missing = hardGate(c, cfg);
        QVERIFY(!missing.passed);
        QVERIFY(std::any_of(missing.diagnostics.begin(), missing.diagnostics.end(), [](auto& d) { return d.code == "gate.missing_role"; }));
        cfg.requiredRoles = {TrackRole::Lead};
        auto low = c; low.tracks[0].notes[0].pitch = 20;
        QVERIFY(!hardGate(low, cfg).passed);  // outside synth lead range
        cfg.rangeExceptions = {TrackRole::Lead};
        QVERIFY(hardGate(low, cfg).passed);  // configured artistic exception
        cfg.rangeExceptions.clear();
        cfg.exactBars = 12;
        QVERIFY(!hardGate(c, cfg).passed);
        cfg.exactBars = 8;
        auto ref = c; ref.tracks[0].locked = true;
        auto changed = ref; changed.tracks[0].notes[3].pitch = 74;
        cfg.lockReference = &ref;
        auto lk = hardGate(changed, cfg);
        QVERIFY(!lk.passed);
        QVERIFY(std::any_of(lk.diagnostics.begin(), lk.diagnostics.end(), [](auto& d) { return d.code == "gate.lock_violated"; }));
        auto invalid = c; invalid.tracks[0].notes[0].velocity = 0;
        cfg.lockReference = nullptr;
        QVERIFY(!hardGate(invalid, cfg).passed);
    }
    void catalogHas30Metrics() {
        QVERIFY(metricCatalog().size() >= 30);
        std::set<std::string> ids;
        std::set<MetricCategory> cats;
        for (auto& m : metricCatalog()) { QVERIFY(ids.insert(m.id).second); cats.insert(m.category); QVERIFY(m.description.size() > 15); }
        QCOMPARE(cats.size(), std::size_t(6));
        gen::ComposeRequest req; req.preset = "progressive_trance"; req.seed = 3;
        auto song = gen::composeSong(req).value();
        auto m = computeMetrics(song);
        QCOMPARE(m.size(), metricCatalog().size());
        for (auto& r : m) {
            QVERIFY2(r.unknown || (r.value >= 0 && r.value <= 1), r.id.c_str());
            QVERIFY(r.confidence >= 0 && r.confidence <= 1);
            QVERIFY(!r.explanation.empty());
        }
        Composition empty;
        for (auto& r : computeMetrics(empty)) QVERIFY2(r.unknown, r.id.c_str());  // no data -> unknown, never zero
    }
    // MG-078
    void harmonyConsonantVsDissonant() {
        auto cons = base(); auto diss = base();
        Track a = track(cons, TrackRole::Piano, 0), b = track(diss, TrackRole::Piano, 0);
        for (int bar = 0; bar < 8; ++bar) {
            auto& ch = cons.chords[static_cast<std::size_t>(bar)];
            for (int pcx : ch.pitchClasses) add(cons, a, bar * 1920, 1800, 60 + theory::pc(pcx - 60));
            for (int p : {61, 62, 66, 70}) add(diss, b, bar * 1920, 1800, p);
        }
        cons.tracks.push_back(a); diss.tracks.push_back(b);
        auto mc = computeMetrics(cons), md = computeMetrics(diss);
        QVERIFY(val(mc, "harmony.scale_alignment") > val(md, "harmony.scale_alignment"));
        QVERIFY(val(mc, "harmony.chord_tone_ratio") > val(md, "harmony.chord_tone_ratio"));
        QVERIFY(val(md, "harmony.dissonance_rate") > val(mc, "harmony.dissonance_rate"));
        QVERIFY(!findMetric(md, "harmony.dissonance_rate")->explanation.empty());
    }
    // MG-079
    void melodyMotifVsRandom() {
        auto mot = base(); auto rnd = base();
        Track a = track(mot, TrackRole::Lead, 0), b = track(rnd, TrackRole::Lead, 0);
        const int cell[] = {72, 74, 76, 74};
        RandomStream rng(4);
        for (int i = 0; i < 64; ++i) {
            add(mot, a, i * 240, 220, cell[i % 4] + (i / 16 % 2 ? 2 : 0));
            add(rnd, b, i * 240, 220, rng.range(55, 90));
        }
        mot.tracks.push_back(a); rnd.tracks.push_back(b);
        auto mm = computeMetrics(mot), mr = computeMetrics(rnd);
        QVERIFY(val(mm, "melody.motif_recurrence") > val(mr, "melody.motif_recurrence"));
        QVERIFY(val(mm, "melody.stepwise_ratio") > val(mr, "melody.stepwise_ratio"));
        QVERIFY(val(mr, "melody.pitch_entropy") > val(mm, "melody.pitch_entropy"));
    }
    // MG-080
    void rhythmKnownExamples() {
        auto st = base(); auto sy = base();
        Track a = track(st, TrackRole::Lead, 0), b = track(sy, TrackRole::Lead, 0);
        for (int i = 0; i < 32; ++i) add(st, a, i * 480, 400, 72);                // quarters on the beat
        for (int i = 0; i < 32; ++i) add(sy, b, i * 480 + 240, 200, 72);          // all off-beat
        st.tracks.push_back(a); sy.tracks.push_back(b);
        auto ms = computeMetrics(st), my = computeMetrics(sy);
        QVERIFY(val(my, "rhythm.syncopation") > val(ms, "rhythm.syncopation"));
        QVERIFY(val(ms, "rhythm.meter_coherence") > val(my, "rhythm.meter_coherence"));
        auto again = computeMetrics(st);
        QCOMPARE(val(again, "rhythm.syncopation"), val(ms, "rhythm.syncopation"));  // stable
    }
    // MG-081
    void arrangementOvercrowded() {
        auto crowded = base(); auto clean = base();
        for (int k = 0; k < 4; ++k) {
            Track t = track(crowded, TrackRole::Piano, k);
            for (int i = 0; i < 32; ++i) add(crowded, t, i * 240, 240, 64 + (i % 3));
            crowded.tracks.push_back(t);
        }
        Track bass = track(clean, TrackRole::Bass, 0), lead = track(clean, TrackRole::Lead, 1);
        for (int i = 0; i < 16; ++i) { add(clean, bass, i * 960, 900, 36); add(clean, lead, i * 960, 900, 76); }
        clean.tracks.push_back(bass); clean.tracks.push_back(lead);
        auto mc = computeMetrics(crowded), ml = computeMetrics(clean);
        QVERIFY(val(mc, "arrangement.register_collisions") > val(ml, "arrangement.register_collisions"));
        QVERIFY(val(ml, "arrangement.role_separation") > val(mc, "arrangement.role_separation"));
        QVERIFY(findMetric(mc, "arrangement.register_collisions")->explanation.find("collision") != std::string::npos);
    }
    // MG-082
    void longFormCoherentVsShuffled() {
        gen::ComposeRequest req; req.preset = "progressive_trance"; req.seed = 9;
        auto song = gen::composeSong(req).value();
        auto shuffled = song;
        // reverse the energy plan: sections keep their notes but the planned arc is inverted
        for (auto& s : shuffled.sections) s.energy = 1.0 - s.energy;
        auto mc = computeMetrics(song), ms = computeMetrics(shuffled);
        QVERIFY(val(mc, "longform.energy_arc_fit") > val(ms, "longform.energy_arc_fit"));
        QVERIFY(val(mc, "longform.theme_recurrence") > 0.0);
        QCOMPARE(val(mc, "longform.final_resolution"), 1.0);
    }
    // MG-083
    void expressionFlatVsExpressive() {
        auto flat = base(); auto expr = base();
        Track a = track(flat, TrackRole::Lead, 0), b = track(expr, TrackRole::Lead, 0);
        for (int i = 0; i < 64; ++i) {
            add(flat, a, i * 240, 240, 72, 90);
            int v = 50 + static_cast<int>(60 * std::sin(3.14159 * (i % 16) / 15.0));
            add(expr, b, i * 240 + (i % 3) * 7, 120 + (i % 4) * 30, 72, v);
        }
        flat.tracks.push_back(a); expr.tracks.push_back(b);
        auto mf = computeMetrics(flat), me = computeMetrics(expr);
        QVERIFY(val(me, "expression.velocity_range") > val(mf, "expression.velocity_range"));
        QVERIFY(val(me, "expression.articulation_variety") > val(mf, "expression.articulation_variety"));
        QVERIFY(val(me, "expression.microtiming") > val(mf, "expression.microtiming"));
        auto w = weightProfileFor("jazz").value();
        QVERIFY(w.weights.count("expression.microtiming"));  // genre weights configurable
    }
    // MG-084
    void promptAdherenceReportsMismatch() {
        gen::ComposeRequest req; req.preset = "progressive_trance"; req.tempo = 128; req.key = KeySignature{2, "minor"}; req.seed = 5;
        auto song = gen::composeSong(req).value();
        auto ok = promptAdherence(ai::compilePrompt("progressive trance at 128 bpm in D minor, 5 minutes, with piano and strings"), song);
        QVERIFY(!ok.hardViolations);
        QVERIFY(ok.score > 0.8);
        auto bad = promptAdherence(ai::compilePrompt("jazz at 90 bpm in F# major, 2 minutes, with guitar"), song);
        QVERIFY(bad.hardViolations);
        QVERIFY(bad.score < ok.score);
        int unsatisfiedHard = 0;
        for (auto& i : bad.items) if (i.hard && !i.satisfied) ++unsatisfiedHard;
        QVERIFY(unsatisfiedHard >= 2);  // tempo and key mismatches surfaced, not averaged away
        auto key = estimateKey(song);
        QCOMPARE(key.key.tonic, 2);
    }
    // MG-085
    void originalityFlagsCopiedMotif() {
        ReferenceCorpus corpus;
        std::vector<Note> ref;
        const int tune[] = {67, 69, 71, 67, 71, 72, 74, 72, 71, 69, 67, 66, 67};
        for (int i = 0; i < 13; ++i) ref.push_back({0, Tick(i * 240), 220, tune[i], 90});
        QVERIFY(corpus.add("fixture:original-tune-1", "original", ref).ok());
        QVERIFY(!corpus.add("scraped", "unknown", ref).ok());
        auto copied = base();
        Track t = track(copied, TrackRole::Lead, 0);
        for (int i = 0; i < 13; ++i) add(copied, t, 3840 + i * 480, 440, tune[i] + 5);  // transposed and augmented copy
        copied.tracks.push_back(t);
        auto r = screenOriginality(copied, corpus);
        QVERIFY(r.flagged);
        QVERIFY(r.maxOverlap > 0.5);
        QVERIFY(r.disclaimer.find("not a legal") != std::string::npos);
        gen::ComposeRequest req; req.preset = "ambient"; req.seed = 1;
        auto fresh = screenOriginality(gen::composeSong(req).value(), corpus);
        QVERIFY(!fresh.flagged);
    }
    // MG-086
    void compositeScores() {
        std::vector<MetricResult> m = {{"a", MetricCategory::Melody, 0.8, 1, false, "x"}, {"b", MetricCategory::Melody, 0.2, 1, false, "x"},
                                       {"c", MetricCategory::Melody, 0.0, 0, true, "no data"}};
        WeightProfile w{"t", {{"a", 1.0}, {"b", 1.0}, {"c", 2.0}}, {}};
        auto s = compositeScore(m, w);
        QVERIFY(std::abs(s.score - 0.5) < 1e-9);          // unknown c excluded, not scored as zero
        QVERIFY(std::abs(s.coverage - 0.5) < 1e-9);
        QCOMPARE(s.excluded, std::vector<std::string>{"c"});
        WeightProfile zero{"z", {{"a", 0.0}, {"b", 0.0}}, {}};
        auto sz = compositeScore(m, zero);
        QCOMPARE(sz.score, 0.0);
        QCOMPARE(sz.coverage, 0.0);
        WeightProfile target{"t", {{"a", 1.0}}, {{"a", 0.5}}};
        QVERIFY(std::abs(compositeScore(m, target).score - 0.7) < 1e-9);
        QVERIFY(genreWeightProfiles().size() >= 10);
        for (auto& p : genreWeightProfiles()) {
            double sum = 0; for (auto& [k, v] : p.weights) { QVERIFY(v >= 0); sum += v; }
            QVERIFY(std::abs(sum - 1.0) < 1e-9);  // normalized
            for (auto& [k, v] : p.weights) QVERIFY2(std::any_of(metricCatalog().begin(), metricCatalog().end(), [&](auto& mi) { return mi.id == k; }), k.c_str());
        }
    }
    // MG-615: no tagged notes -> unknown (never 0), and it is excluded from the composite
    void themeRecurrenceUnknownWithoutTags() {
        auto c = base(8);
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.8, 0.5, false}};
        c.motifs.push_back({"HOOK", {0, 1, 2}, {480, 480, 480}, "declared, never played"});
        Track lead = track(c, TrackRole::Lead, 0);
        for (int i = 0; i < 16; ++i) add(c, lead, i * 960, 900, 72);
        c.tracks.push_back(lead);
        const auto m = computeMetrics(c);
        const auto r = findMetric(m, "longform.theme_recurrence");
        QVERIFY(r && r->unknown);
        QVERIFY2(r->explanation.find("no notes tagged") != std::string::npos, r->explanation.c_str());
        const auto cs = compositeScore(m, weightProfileFor("synthwave").value());
        QVERIFY(std::find(cs.excluded.begin(), cs.excluded.end(), "longform.theme_recurrence") != cs.excluded.end());
    }
    void themeRecurrenceUnknownForImportedMidi() {
        gen::ComposeRequest req; req.preset = "progressive_trance"; req.seed = 9;
        auto song = gen::composeSong(req).value();
        QVERIFY(val(computeMetrics(song), "longform.theme_recurrence") > 0.0);
        midi::ImportReport rep;
        auto imported = midi::smfToComposition(midi::compositionToSmf(song), rep);
        QVERIFY(imported.ok());
        Composition c = imported.value();
        c.sections = song.sections;  // even with the song's sections, untagged MIDI carries no theme evidence
        const auto r = findMetric(computeMetrics(c), "longform.theme_recurrence");
        QVERIFY(r && r->unknown);
    }
    void themeRecurrencePicksMostRecurrentMotif() {
        auto c = base(12);
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.8, 0.5, false}, {"c", "chorus", 8, 4, 0.8, 0.5, false}};
        c.motifs.push_back({"VERSE", {0, 1}, {480, 480}, "t"});
        c.motifs.push_back({"HOOK", {0, 2}, {480, 480}, "t"});
        Track lead = track(c, TrackRole::Lead, 0);
        auto tagged = [&](int bar, const char* id) { add(c, lead, c.timeMap.barToTick(bar), 480, 72); lead.notes.back().motifId = id; };
        tagged(0, "VERSE"); tagged(4, "HOOK"); tagged(8, "HOOK");
        c.tracks.push_back(lead);
        auto r = findMetric(computeMetrics(c), "longform.theme_recurrence");
        QVERIFY(r && !r->unknown);
        QVERIFY(std::abs(r->value - 2.0 / 3.0) < 1e-9);
        QVERIFY2(r->explanation.find("HOOK") != std::string::npos, r->explanation.c_str());
        // tie: the first recorded motif wins
        c.tracks.back().notes.pop_back();
        r = findMetric(computeMetrics(c), "longform.theme_recurrence");
        QVERIFY(r && !r->unknown && std::abs(r->value - 1.0 / 3.0) < 1e-9);
        QVERIFY2(r->explanation.find("VERSE") != std::string::npos, r->explanation.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_analysis, TestAnalysis)
#include "test_analysis.moc"
