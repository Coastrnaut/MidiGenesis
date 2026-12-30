// MG-077..MG-086 evaluation tests with synthetic contrast fixtures (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>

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
// MG-617: independent mirror of the lab reference docs/lab/songs2/melody.py over named tracks (top note per onset
// across the tracks, intervals between consecutive onsets; stepwise over nonzero moves, entropy over min(12,|i|)
// normalized by log2(13), range (hi - lo) / 24).
struct LabMelody { double stepwise = 0, entropy = 0, range = 0; };
LabMelody labMelody(const Composition& c, const std::set<std::string>& names) {
    std::map<Tick, int> top;
    for (const auto& t : c.tracks)
        if (names.count(t.name))
            for (const auto& n : t.notes) { auto it = top.find(n.start); if (it == top.end() || n.pitch > it->second) top[n.start] = n.pitch; }
    std::vector<int> line;
    for (auto& [k, p] : top) line.push_back(p);
    std::vector<int> iv;
    for (std::size_t i = 1; i < line.size(); ++i) iv.push_back(line[i] - line[i - 1]);
    LabMelody r;
    int nz = 0, steps = 0;
    std::map<int, double> h;
    for (int x : iv) { if (x) { ++nz; if (std::abs(x) <= 2) ++steps; } h[std::min(12, std::abs(x))] += 1; }
    r.stepwise = nz ? double(steps) / nz : 0;
    double e = 0;
    for (auto& [k, v] : h) { double q = v / double(iv.size()); e -= q * std::log2(q); }
    r.entropy = e / std::log2(13.0);
    r.range = double(*std::max_element(line.begin(), line.end()) - *std::min_element(line.begin(), line.end())) / 24.0;
    return r;
}
// Verse lead (bars 0-3) and chorus lead (bars 4-7) with different interval profiles; one shared onset where the
// chorus track is higher (tests the top-note rule across tracks).
Composition splitMelodySong(const std::vector<int>& chorus) {
    Composition c = base(8);
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.8, 0.5, false}};
    Track v; v.id = c.allocateId(); v.role = TrackRole::Lead; v.channel = 0; v.name = "VOX_VERSE";
    Track ch; ch.id = c.allocateId(); ch.role = TrackRole::Lead; ch.channel = 1; ch.name = "VOX_CHORUS";
    const int verse[] = {60, 62, 64, 62, 60, 62, 64, 65, 64, 62, 60, 59, 60, 62, 64, 62};
    for (int i = 0; i < 16; ++i) add(c, v, i * 480, 450, verse[i]);
    for (std::size_t i = 0; i < chorus.size(); ++i) add(c, ch, 7680 + static_cast<Tick>(i) * 480, 450, chorus[i]);
    add(c, ch, 7 * 480, 450, 69);  // same onset as a verse note, higher: the merged line keeps 69
    c.tracks.push_back(v);
    c.tracks.push_back(ch);
    return c;
}
const std::vector<int> kChorus = {67, 72, 69, 76, 72, 67, 64, 72, 71, 67, 74, 79, 72, 67, 72, 76};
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
        // FR-002: dissonance is measured, not forbidden: the dissonant song passes the hard gate like the consonant one.
        GateConfig gate; gate.requiredRoles = {TrackRole::Piano}; gate.exactBars = 8;
        QVERIFY(hardGate(cons, gate).passed);
        QVERIFY(hardGate(diss, gate).passed);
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
        // SC-001: the other rhythm metrics order known examples too. The uneven song has another bar pattern (in sixteenths)
        // and another number of notes from bar to bar; `st` repeats four quarters.
        auto uneven = base();
        Track u = track(uneven, TrackRole::Lead, 0);
        const std::vector<std::vector<int>> patterns = {{0, 4, 8, 12}, {2, 3, 9}, {0, 1, 2, 5, 7, 11, 14}, {6}};
        for (int bar = 0; bar < 8; ++bar)
            for (int step : patterns[static_cast<std::size_t>(bar % 4)]) add(uneven, u, bar * 1920 + step * 120, 100, 72);
        uneven.tracks.push_back(u);
        const auto mu = computeMetrics(uneven);
        QCOMPARE(val(ms, "rhythm.groove_consistency"), 1.0);
        QVERIFY(val(mu, "rhythm.groove_consistency") >= 0.0 && val(mu, "rhythm.groove_consistency") < 1.0);
        QCOMPARE(val(ms, "rhythm.density_consistency"), 1.0);
        QVERIFY(val(mu, "rhythm.density_consistency") >= 0.0 && val(mu, "rhythm.density_consistency") < 1.0);
        QCOMPARE(val(ms, "rhythm.diversity"), 0.0);  // one distance between onsets
        QVERIFY(val(mu, "rhythm.diversity") > 0.0);
        auto onBeat = base(); auto offBeat = base();
        Track on = track(onBeat, TrackRole::Lead, 0), off = track(offBeat, TrackRole::Lead, 0);
        for (int i = 0; i < 64; ++i) {
            add(onBeat, on, i * 240, 200, 72, i % 2 == 0 ? 100 : 84);   // louder on the beat
            add(offBeat, off, i * 240, 200, 72, i % 2 == 0 ? 84 : 100);  // louder between the beats
        }
        onBeat.tracks.push_back(on); offBeat.tracks.push_back(off);
        // 0.5 + (difference of the mean velocities) / 64: 16 / 64 = 0.25 to either side.
        QCOMPARE(val(computeMetrics(onBeat), "rhythm.accent_alignment"), 0.75);
        QCOMPARE(val(computeMetrics(offBeat), "rhythm.accent_alignment"), 0.25);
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
        // FR-002: the dense song is not refused, and a weight profile that leaves collisions out does not mark it down.
        GateConfig gate; gate.requiredRoles = {TrackRole::Piano};
        QVERIFY(hardGate(crowded, gate).passed);
        WeightProfile strict; strict.name = "test"; strict.weights = {{"rhythm.meter_coherence", 1.0}, {"arrangement.register_collisions", 1.0}};
        strict.targets = {{"arrangement.register_collisions", 0.0}};
        WeightProfile dense = strict; dense.weights["arrangement.register_collisions"] = 0.0;
        // Crowded: half of the eighths are on beats (0.5) and every note collides (fit 0). Clean: all on beats, no collision.
        QCOMPARE(compositeScore(mc, strict).score, 0.25);
        QCOMPARE(compositeScore(mc, dense).score, 0.5);
        QCOMPARE(compositeScore(ml, strict).score, compositeScore(ml, dense).score);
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
        // The same six two-bar blocks in the planned order and shuffled. Notes per block: 2, 4, 6, 8, 6, 2; block 5 has the
        // tonic chord, the others the dominant. The energy plan belongs to the places, so it stays.
        const auto plan = [](const std::vector<int>& order) {
            auto c = base(12);
            const ChordEvent tonic = c.chords[0], dominant = c.chords[2];
            const int count[] = {2, 4, 6, 8, 6, 2};
            const double energy[] = {0.2, 0.4, 0.6, 0.8, 0.6, 0.2};
            c.sections.clear();
            Track t = track(c, TrackRole::Lead, 0);
            for (int place = 0; place < 6; ++place) {
                const int block = order[static_cast<std::size_t>(place)];
                c.sections.push_back({"s" + std::to_string(place), "custom", place * 2, 2, energy[place], 0.5, false});
                for (int i = 0; i < count[block]; ++i) add(c, t, place * 3840 + i * 480, 400, 72);
                for (int bar = place * 2; bar < place * 2 + 2; ++bar) {
                    ChordEvent chord = block == 5 ? tonic : dominant;
                    chord.start = bar * 1920;
                    c.chords[static_cast<std::size_t>(bar)] = chord;
                }
            }
            c.tracks.push_back(t);
            return computeMetrics(c);
        };
        const auto coherent = plan({0, 1, 2, 3, 4, 5}), mixed = plan({3, 0, 2, 5, 4, 1});
        QVERIFY(val(coherent, "longform.energy_arc_fit") > 0.99);  // the densities follow the energies exactly
        QVERIFY(val(mixed, "longform.energy_arc_fit") >= 0.0 && val(mixed, "longform.energy_arc_fit") < 0.5);
        // Steps between neighbours: 2+2+2+2+4 = 12 against 6+4+4+4+2 = 20 (of 8 notes at most, over five steps).
        QVERIFY(std::abs(val(coherent, "longform.transition_smoothness") - 0.7) < 1e-9);
        QVERIFY(std::abs(val(mixed, "longform.transition_smoothness") - 0.5) < 1e-9);
        QCOMPARE(val(coherent, "longform.final_resolution"), 1.0);
        QCOMPARE(val(mixed, "longform.final_resolution"), 0.0);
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
        QCOMPARE(estimateKey(song, KeyEvidence::NotesOnly).key.tonic, 2);
    }
    // Defect fix (research, 2026-12-03): NotesOnly never reads the chord map; the default keeps the cadential
    // emphasis. Notes C2 D E F G2 A2 B: C major on notes alone, A minor once the last chord root A is emphasised.
    void keyEstimateNotesOnlyIgnoresChords() {
        Composition c;
        c.key = {0, "major"};
        Track t;
        t.role = TrackRole::Lead;
        Tick at = 0;
        for (int p : {60, 72, 62, 64, 65, 67, 79, 69, 81, 71}) { t.notes.push_back({c.allocateId(), at, 480, p, 90}); at += 480; }
        c.tracks = {t};
        auto bare = estimateKey(c, KeyEvidence::NotesOnly);
        QCOMPARE(bare.key.tonic, 0);
        QCOMPARE(bare.key.scale, std::string("major"));
        c.chords.push_back({0, 1920, "Am", "vi", 9, {9, 0, 4}, -1, false});
        auto notesOnly = estimateKey(c, KeyEvidence::NotesOnly);
        QCOMPARE(notesOnly.key.tonic, 0);
        QCOMPARE(notesOnly.correlation, bare.correlation);
        auto withChord = estimateKey(c);  // historical default, unchanged
        QCOMPARE(withChord.key.tonic, 9);
        QCOMPARE(withChord.key.scale, std::string("minor"));
    }
    // MG-085
    void originalityFlagsCopiedMotif() {
        // MG-1026: the fingerprint of a known melody keeps its values (steps held at an octave, lengths up to four times as long).
        std::vector<Note> known;
        const int pitches[] = {60, 64, 62, 79, 60, 65, 65, 72}, lengths[] = {480, 240, 240, 960, 480, 120, 480, 480};
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.start = i * 960;
            n.pitch = pitches[i];
            n.duration = lengths[i];
            known.push_back(n);
        }
        const std::vector<std::uint64_t> wanted{0x166db8e0cafd315eull, 0xbfb247fbb01a37b0ull};
        QCOMPARE(fingerprint(known).grams, wanted);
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
    // MG-617: the melody metrics read every Lead-role track merged (top note per onset) and match the lab reference.
    void wholeMelodyMergesAllLeads() {
        const auto c = splitMelodySong(kChorus);
        const auto src = melodySource(c);
        QVERIFY(src.kind == MelodySourceKind::Lead);
        QCOMPARE(src.tracks, (std::vector<std::string>{"VOX_VERSE", "VOX_CHORUS"}));
        QVERIFY2(src.note.find("no Lead-role track") == std::string::npos, src.note.c_str());
        QCOMPARE(melodySourceKindName(src.kind), std::string("lead"));
        const auto line = melodyNotes(c);
        QCOMPARE(line.size(), std::size_t(32));
        QCOMPARE(line[7].pitch, 69);
        const auto ref = labMelody(c, {"VOX_VERSE", "VOX_CHORUS"});
        const auto m = computeMetrics(c);
        QVERIFY(std::abs(val(m, "melody.stepwise_ratio") - ref.stepwise) < 1e-9);
        QVERIFY(std::abs(val(m, "melody.interval_entropy") - ref.entropy) < 1e-9);
        QVERIFY(std::abs(val(m, "melody.range_usage") - ref.range) < 1e-9);
        const auto verseOnly = labMelody(c, {"VOX_VERSE"});
        QVERIFY(std::abs(val(m, "melody.stepwise_ratio") - verseOnly.stepwise) > 0.05);  // not the first lead alone
        const auto st = findMetric(m, "melody.stepwise_ratio");
        QVERIFY2(st->explanation.find("lead tracks VOX_VERSE, VOX_CHORUS") != std::string::npos, st->explanation.c_str());
    }
    void wholeMelodyFollowsChorusEdit() {
        const auto m1 = computeMetrics(splitMelodySong(kChorus));
        std::vector<int> edited = kChorus;
        for (std::size_t i = 0; i < edited.size(); ++i) edited[i] = 72 + static_cast<int>(i % 4);  // stepwise chant
        const auto m2 = computeMetrics(splitMelodySong(edited));
        int changed = 0;
        for (const char* id : {"melody.stepwise_ratio", "melody.interval_entropy", "melody.range_usage"})
            if (std::abs(val(m1, id) - val(m2, id)) > 0.02) ++changed;
        QVERIFY(changed >= 1);
    }
    void wholeMelodyWithoutLeadUsesThemeTracks() {
        Composition c = base(8);
        Track horns = track(c, TrackRole::Brass, 0), violins = track(c, TrackRole::Strings, 1), pad = track(c, TrackRole::Pad, 2), bass = track(c, TrackRole::Bass, 3);
        horns.name = "HORNS"; violins.name = "VIOLINS"; pad.name = "PAD"; bass.name = "BASS";
        for (int i = 0; i < 8; ++i) { add(c, horns, i * 480, 450, 60 + (i % 3) * 2); horns.notes.back().motifId = "HERO"; }
        for (int i = 0; i < 8; ++i) { add(c, violins, 3840 + i * 480, 450, 72 + (i % 2) * 5); violins.notes.back().motifId = "RISE"; }
        for (int i = 0; i < 8; ++i) add(c, pad, i * 1920, 1900, 96);  // highest track, but no theme: not melody
        for (int i = 0; i < 8; ++i) { add(c, bass, i * 960, 900, 40); bass.notes.back().motifId = "RIFF"; }  // bass themes never count
        c.tracks = {horns, violins, pad, bass};
        const auto src = melodySource(c);
        QVERIFY(src.kind == MelodySourceKind::Theme);
        QCOMPARE(src.tracks, (std::vector<std::string>{"HORNS", "VIOLINS"}));
        QVERIFY2(src.note.find("no Lead-role track") != std::string::npos, src.note.c_str());
        const auto m = computeMetrics(c);
        const auto ref = labMelody(c, {"HORNS", "VIOLINS"});
        QVERIFY(std::abs(val(m, "melody.stepwise_ratio") - ref.stepwise) < 1e-9);
        QVERIFY(std::abs(val(m, "melody.interval_entropy") - ref.entropy) < 1e-9);
        const auto st = findMetric(m, "melody.interval_entropy");
        QVERIFY2(st->explanation.find("no Lead-role track") != std::string::npos, st->explanation.c_str());
    }
    void wholeMelodyFallbackSaysNoLead() {
        Composition c = base(8);
        Track piano = track(c, TrackRole::Piano, 0), pad = track(c, TrackRole::Pad, 1);
        piano.name = "KEYS"; pad.name = "AIR";
        for (int i = 0; i < 16; ++i) add(c, piano, i * 480, 450, 60 + (i % 5));
        for (int i = 0; i < 16; ++i) add(c, pad, i * 480, 450, 80 + (i % 3));
        c.tracks = {piano, pad};
        const auto src = melodySource(c);
        QVERIFY(src.kind == MelodySourceKind::Fallback);
        QCOMPARE(src.tracks, (std::vector<std::string>{"AIR"}));
        QVERIFY2(src.note.find("no Lead-role track") != std::string::npos && src.note.find("AIR") != std::string::npos, src.note.c_str());
        const auto st = findMetric(computeMetrics(c), "melody.stepwise_ratio");
        QVERIFY(st && !st->unknown);
        QVERIFY2(st->explanation.find("no Lead-role track") != std::string::npos, st->explanation.c_str());
    }
    void wholeMelodyNoMelodyIsUnknown() {
        Composition c = base(4);
        Track drums = track(c, TrackRole::Drums, 9);
        for (int i = 0; i < 16; ++i) add(c, drums, i * 480, 100, 36);
        c.tracks = {drums};
        const auto src = melodySource(c);
        QVERIFY(src.kind == MelodySourceKind::None && src.tracks.empty());
        QVERIFY2(src.note.find("no Lead-role track") != std::string::npos, src.note.c_str());
        for (const char* id : {"melody.stepwise_ratio", "melody.interval_entropy", "melody.range_usage"}) {
            const auto r = findMetric(computeMetrics(c), id);
            QVERIFY(r && r->unknown);
            QVERIFY2(r->explanation.find("no melody track") != std::string::npos, r->explanation.c_str());
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_analysis, TestAnalysis)
#include "test_analysis.moc"
