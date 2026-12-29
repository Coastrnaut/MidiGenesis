// MG-021..MG-030 music theory acceptance tests (written before the implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <set>

#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::theory;

namespace {
std::set<int> pcsOf(const Chord& c) { auto v = c.pitchClasses(); return {v.begin(), v.end()}; }
std::set<int> S(std::initializer_list<int> l) { return {l}; }
}  // namespace

class TestTheory : public QObject {
    Q_OBJECT
private slots:
    // ---------- MG-021 ----------
    void scalesAllTranspositions() {
        QVERIFY(builtinScales().size() >= 15);
        for (const auto& s : builtinScales()) {
            QCOMPARE(s.intervals.front(), 0);
            QVERIFY(std::is_sorted(s.intervals.begin(), s.intervals.end()));
            for (int t = 0; t < 12; ++t) {
                auto pcs = scalePitchClasses(t, s);
                QCOMPARE(pcs.size(), s.intervals.size());
                for (std::size_t i = 0; i < pcs.size(); ++i) QCOMPARE(pcs[i], (t + s.intervals[i]) % 12);
                for (int p = 0; p < 128; ++p) {
                    int snapped = snapToScale(p, t, s);
                    QVERIFY(inScale(snapped, t, s));
                    QVERIFY(std::abs(snapped - p) <= 6);
                }
            }
        }
        QCOMPARE(scalePitchClasses(2, findScale("dorian").value()), (std::vector<int>{2, 4, 5, 7, 9, 11, 0}));
        QCOMPARE(scalePitchClasses(9, findScale("harmonic_minor").value()), (std::vector<int>{9, 11, 0, 2, 4, 5, 8}));
        QCOMPARE(scalePitchClasses(0, findScale("minor_pentatonic").value()), (std::vector<int>{0, 3, 5, 7, 10}));
        QVERIFY(!findScale("nonexistent").ok());
    }
    void degreesAcrossOctaves() {
        auto major = findScale("major").value();
        QCOMPARE(degreeToPitch(0, 60, major), 60);
        QCOMPARE(degreeToPitch(7, 60, major), 72);
        QCOMPARE(degreeToPitch(-1, 60, major), 59);
        QCOMPARE(degreeToPitch(9, 60, major), 76);
        QCOMPARE(degreeOf(64, 0, major), 2);
        QCOMPARE(degreeOf(61, 0, major), -1);
    }
    void spellingReferenceFixtures() {
        auto sp = [](const char* tonic, const char* scale) {
            auto r = spellScale(tonic, findScale(scale).value());
            return r.ok() ? r.value() : std::vector<std::string>{"ERR"};
        };
        QCOMPARE(sp("D", "dorian"), (std::vector<std::string>{"D", "E", "F", "G", "A", "B", "C"}));
        QCOMPARE(sp("Bb", "major"), (std::vector<std::string>{"Bb", "C", "D", "Eb", "F", "G", "A"}));
        QCOMPARE(sp("F#", "major"), (std::vector<std::string>{"F#", "G#", "A#", "B", "C#", "D#", "E#"}));
        QCOMPARE(sp("Gb", "major"), (std::vector<std::string>{"Gb", "Ab", "Bb", "Cb", "Db", "Eb", "F"}));
        QCOMPARE(sp("A", "harmonic_minor"), (std::vector<std::string>{"A", "B", "C", "D", "E", "F", "G#"}));
        QCOMPARE(sp("D", "minor"), (std::vector<std::string>{"D", "E", "F", "G", "A", "Bb", "C"}));
        // every major key: 7 distinct letters
        for (const char* t : {"C", "G", "D", "A", "E", "B", "F#", "C#", "F", "Bb", "Eb", "Ab", "Db", "Gb", "Cb"}) {
            auto names = sp(t, "major");
            std::set<char> letters;
            for (auto& n : names) letters.insert(n[0]);
            QCOMPARE(letters.size(), std::size_t(7));
        }
        QCOMPARE(pitchClassFromName("E#").value(), 5);
        QCOMPARE(pitchClassFromName("Cb").value(), 11);
        QVERIFY(!pitchClassFromName("H").ok());
        QVERIFY(keyPrefersFlats(5, "major"));
        QVERIFY(keyPrefersFlats(2, "minor"));
        QVERIFY(!keyPrefersFlats(7, "major"));
    }
    void userScales() {
        auto u = makeUserScale("my_scale", {0, 1, 4, 5, 7, 8, 10});
        QVERIFY(u.ok());
        QVERIFY(!makeUserScale("bad", {0, 2, 2, 4}).ok());
        QVERIFY(!makeUserScale("bad", {1, 3}).ok());
        QVERIFY(!makeUserScale("bad", {0, 12}).ok());
        QVERIFY(!makeUserScale("", {0, 2}).ok());
    }

    // ---------- MG-022 ----------
    void chordSymbolsRealize() {
        struct C { const char* sym; int root; std::set<int> pcs; int bass; };
        const C cases[] = {
            {"C", 0, S({0, 4, 7}), -1}, {"Cm", 0, S({0, 3, 7}), -1}, {"Cdim", 0, S({0, 3, 6}), -1}, {"Caug", 0, S({0, 4, 8}), -1},
            {"Cmaj7", 0, S({0, 4, 7, 11}), -1}, {"F#m7b5", 6, S({6, 9, 0, 4}), -1}, {"Bb7/D", 10, S({10, 2, 5, 8}), 2},
            {"Ebsus4", 3, S({3, 8, 10}), -1}, {"G13", 7, S({7, 11, 2, 5, 9, 4}), -1}, {"Adim7", 9, S({9, 0, 3, 6}), -1},
            {"Dm9", 2, S({2, 5, 9, 0, 4}), -1}, {"E5", 4, S({4, 11}), -1}, {"Cadd9", 0, S({0, 4, 7, 2}), -1},
            {"C7#9", 0, S({0, 4, 7, 10, 3}), -1}, {"Cm(maj7)", 0, S({0, 3, 7, 11}), -1}, {"C6", 0, S({0, 4, 7, 9}), -1},
            {"Cø7", 0, S({0, 3, 6, 10}), -1}, {"C+", 0, S({0, 4, 8}), -1}, {"Csus2", 0, S({0, 2, 7}), -1}};
        for (const auto& c : cases) {
            auto r = parseChordSymbol(c.sym);
            QVERIFY2(r.ok(), c.sym);
            QCOMPARE(r.value().root, c.root);
            QCOMPARE(pcsOf(r.value()), c.pcs);
            QCOMPARE(r.value().bass, c.bass);
        }
        QVERIFY(QString::fromStdString(parseChordSymbol("Bbm7").value().symbol(true)) == "Bbm7");
    }
    void chordSymbolsRejected() {
        for (const char* bad : {"", "H", "C2", "Cxyz", "C/", "C/X", "C//E", "m7", "C#b"}) {
            auto r = parseChordSymbol(bad);
            QVERIFY2(!r.ok(), bad);
            QVERIFY(!r.error().message.empty());
        }
        QVERIFY(parseChordSymbol("C2").error().message.find("ambiguous") != std::string::npos);
    }
    void inversions() {
        auto c = parseChordSymbol("C").value();
        QCOMPARE(realizeChord(c, 60, 0), (std::vector<int>{60, 64, 67}));
        QCOMPARE(realizeChord(c, 60, 1), (std::vector<int>{64, 67, 72}));
        QCOMPARE(realizeChord(c, 60, 2), (std::vector<int>{67, 72, 76}));
        auto slash = parseChordSymbol("C/E").value();
        QCOMPARE(realizeChord(slash, 52, 0).front() % 12, 4);
    }

    // ---------- MG-023 ----------
    void romanInMajorAndMinor() {
        KeySignature C{0, "major"}, Am{9, "minor"};
        auto R = [](const char* r, const KeySignature& k) { auto x = romanToChord(r, k); return x.ok() ? pcsOf(x.value()) : std::set<int>{-1}; };
        QCOMPARE(R("I", C), S({0, 4, 7}));
        QCOMPARE(R("ii", C), S({2, 5, 9}));
        QCOMPARE(R("V7", C), S({7, 11, 2, 5}));
        QCOMPARE(R("vii°", C), S({11, 2, 5}));
        QCOMPARE(R("V/V", C), S({2, 6, 9}));
        QCOMPARE(R("V7/ii", C), S({9, 1, 4, 7}));
        QCOMPARE(R("bVII", C), S({10, 2, 5}));
        QCOMPARE(R("iv", C), S({5, 8, 0}));
        QCOMPARE(R("Imaj7", C), S({0, 4, 7, 11}));
        QCOMPARE(R("i", Am), S({9, 0, 4}));
        QCOMPARE(R("V", Am), S({4, 8, 11}));  // raised leading tone
        QCOMPARE(R("III", Am), S({0, 4, 7}));
        QCOMPARE(R("VI", Am), S({5, 9, 0}));
        QCOMPARE(R("ii°", Am), S({11, 2, 5}));
        QVERIFY(!parseRoman("VIII").ok());
        QVERIFY(!parseRoman("V/").ok());
        QVERIFY(!parseRoman("x").ok());
    }
    void progressionsTransposeConsistently() {
        for (int k = 0; k < 12; ++k) {
            KeySignature key{k, "major"};
            const char* prog[] = {"I", "vi", "IV", "V"};
            const int roots[] = {0, 9, 5, 7};
            for (int i = 0; i < 4; ++i) QCOMPARE(romanToChord(prog[i], key).value().root, (k + roots[i]) % 12);
        }
        // MG-023 FR-003 in every scale, not only major: a numeral in key k is the numeral in key 0, moved up k semitones.
        for (const char* scale : {"major", "minor", "dorian", "phrygian", "lydian", "mixolydian"})
            for (const char* text : {"I", "ii", "iii", "IV", "V7", "vi", "vii°", "bVII", "V7/ii", "i", "iv", "VI"}) {
                const auto at0 = romanToChord(text, KeySignature{0, scale});
                QVERIFY2(at0.ok(), text);
                for (int k = 1; k < 12; ++k) {
                    const auto atK = romanToChord(text, KeySignature{k, scale});
                    QVERIFY2(atK.ok(), text);
                    std::set<int> moved;
                    for (int p : pcsOf(at0.value())) moved.insert((p + k) % 12);
                    QCOMPARE(pcsOf(atK.value()), moved);
                    QCOMPARE(atK.value().root, (at0.value().root + k) % 12);
                }
            }
    }
    void cadences() {
        QCOMPARE(classifyCadence("V", "I"), Cadence::Authentic);
        QCOMPARE(classifyCadence("V7", "i"), Cadence::Authentic);
        QCOMPARE(classifyCadence("IV", "I"), Cadence::Plagal);
        QCOMPARE(classifyCadence("ii", "V"), Cadence::Half);
        QCOMPARE(classifyCadence("V", "vi"), Cadence::Deceptive);
        QCOMPARE(classifyCadence("I", "IV"), Cadence::None);
    }

    // ---------- MG-024 ----------
    void grammarSamplesObeyRules() {
        for (const char* genre : {"pop", "classical", "jazz", "trance", "ambient", "modal"}) {
            for (bool minor : {false, true}) {
                auto g = grammarFor(genre, minor);
                for (std::uint64_t seed = 1; seed <= 40; ++seed) {
                    RandomStream rng(seed);
                    ProgressionRequest req;
                    req.bars = 16; req.barsPerChord = 2; req.endCadence = Cadence::Authentic;
                    auto p = generateProgression(g, req, rng);
                    QVERIFY2(p.ok(), genre);
                    int total = 0;
                    for (auto& s : p.value()) total += s.bars;
                    QCOMPARE(total, 16);
                    const auto& v = p.value();
                    for (std::size_t i = 1; i < v.size(); ++i)
                        if (!v[i].exception) QVERIFY2(transitionAllowed(g, v[i - 1].roman, v[i].roman), (v[i - 1].roman + "->" + v[i].roman).c_str());
                    QCOMPARE(classifyCadence(v[v.size() - 2].roman, v.back().roman), Cadence::Authentic);
                }
            }
        }
    }
    void grammarExceptionsLabeledAndDeterministic() {
        auto g = grammarFor("pop", false);
        ProgressionRequest req; req.bars = 32; req.exceptionRate = 0.3;
        RandomStream a(5), b(5);
        auto p1 = generateProgression(g, req, a).value();
        auto p2 = generateProgression(g, req, b).value();
        QCOMPARE(p1.size(), p2.size());
        int exceptions = 0;
        for (std::size_t i = 0; i < p1.size(); ++i) {
            QCOMPARE(p1[i].roman, p2[i].roman);
            if (p1[i].exception) { ++exceptions; QVERIFY(!p1[i].note.empty()); }
        }
        QVERIFY(exceptions > 0);
        ProgressionRequest bad; bad.bars = 3; bad.barsPerChord = 2;
        RandomStream r(1);
        QVERIFY(!generateProgression(g, bad, r).ok());  // duration not divisible -> typed failure
        ProgressionRequest half; half.bars = 8; half.endCadence = Cadence::Half;
        auto ph = generateProgression(g, half, r).value();
        QCOMPARE(classifyCadence(ph[ph.size() - 2].roman, ph.back().roman), Cadence::Half);
    }

    // ---------- MG-025 ----------
    void voiceLeadingMatchesBruteForce() {
        VoiceLeadingOptions opt;
        opt.voices = {{55, 67}, {60, 72}, {64, 76}};
        std::vector<Chord> chords = {parseChordSymbol("C").value(), parseChordSymbol("F").value(), parseChordSymbol("G").value(), parseChordSymbol("C").value()};
        auto vl = voiceLead(chords, opt);
        QVERIFY(vl.ok());
        int cost = 0;
        for (std::size_t i = 1; i < vl.value().size(); ++i) cost += movementCost(vl.value()[i - 1], vl.value()[i]);
        // brute force
        std::vector<std::vector<std::vector<int>>> cands;
        for (auto& c : chords) cands.push_back(candidateVoicings(c, opt));
        int best = 1 << 30;
        std::function<void(std::size_t, const std::vector<int>*, int)> rec = [&](std::size_t i, const std::vector<int>* prev, int acc) {
            if (acc >= best) return;
            if (i == cands.size()) { best = acc; return; }
            for (auto& v : cands[i]) rec(i + 1, &v, acc + (prev ? movementCost(*prev, v) : 0));
        };
        rec(0, nullptr, 0);
        QCOMPARE(cost, best);
        for (auto& v : vl.value()) {
            QCOMPARE(v.size(), std::size_t(3));
            for (std::size_t i = 1; i < v.size(); ++i) QVERIFY(v[i] > v[i - 1]);  // no crossing / unisons
            for (std::size_t i = 0; i < v.size(); ++i) QVERIFY(v[i] >= opt.voices[i].low && v[i] <= opt.voices[i].high);
        }
        VoiceLeadingOptions impossible; impossible.voices = {{60, 60}, {61, 61}, {62, 62}};
        QVERIFY(!voiceLead({parseChordSymbol("C").value()}, impossible).ok());
        // MG-025 FR-002: the spacing limit between neighbouring upper voices. The search with a limit of 5 semitones finds
        // exactly the voicings of the search without one that keep it, and there are some that don't.
        VoiceLeadingOptions wide;
        wide.voices = {{48, 60}, {55, 74}, {60, 84}};
        wide.maxSpacing = 127;
        VoiceLeadingOptions close = wide;
        close.maxSpacing = 5;
        const auto everything = candidateVoicings(chords[0], wide);
        std::vector<std::vector<int>> kept;
        for (const auto& v : everything)
            if (v[2] - v[1] <= 5) kept.push_back(v);
        QVERIFY(!kept.empty() && kept.size() < everything.size());
        QCOMPARE(candidateVoicings(chords[0], close), kept);
        const auto led = voiceLead(chords, close);
        QVERIFY(led.ok());
        for (const auto& v : led.value()) QVERIFY(v[2] - v[1] <= 5);
    }

    // ---------- MG-026 ----------
    void substitutionsRespectLocks() {
        std::vector<std::string> prog = {"I", "IV", "V7", "I", "vi", "IV", "V7", "I"};
        std::vector<bool> locked = {true, false, true, true, false, false, false, true};
        auto original = prog;
        RandomStream rng(3);
        SubstitutionOptions opt; opt.probability = 1.0; opt.tritone = true;
        auto rec = substitute(prog, locked, false, opt, rng);
        for (std::size_t i = 0; i < prog.size(); ++i) if (locked[i]) QCOMPARE(prog[i], original[i]);
        QVERIFY(!rec.empty());
        for (auto& r : rec) { QVERIFY(!locked[r.index]); QCOMPARE(prog[r.index], r.to); QCOMPARE(original[r.index], r.from); QVERIFY(!r.rule.empty()); }
        QVERIFY(std::any_of(rec.begin(), rec.end(), [](auto& r) { return r.rule == "tritone"; }));
        std::vector<std::string> p2 = {"V7", "I"};
        RandomStream r2(1);
        SubstitutionOptions noTri; noTri.probability = 1.0; noTri.diatonic = false; noTri.borrowed = false; noTri.tritone = false;
        QVERIFY(substitute(p2, {false, false}, false, noTri, r2).empty());
        QCOMPARE(romanToChord("bII7", KeySignature{0, "major"}).value().root, 1);
    }

    // ---------- MG-027 ----------
    void modulationAtBoundary() {
        auto plan = planModulation({0, "major"}, {7, "major"});
        QVERIFY(plan.ok());
        QCOMPARE(plan.value().method, std::string("pivot"));
        QVERIFY(!plan.value().pivot.empty());
        auto& to = plan.value().toKeyRomans;
        QCOMPARE(classifyCadence(to[to.size() - 2], to.back()), Cadence::Authentic);
        auto direct = planModulation({0, "major"}, {6, "major"});  // tritone away: no common triad -> direct
        QVERIFY(direct.ok());
        QCOMPARE(direct.value().method, std::string("direct"));

        Composition c;
        c.key = {0, "major"};
        c.sections = {{"a", "verse", 0, 16, 0.5, 0.5, false}};
        QVERIFY(applyModulation(c, 8, {7, "major"}).ok());
        QCOMPARE(c.keyChanges.size(), std::size_t(1));
        QCOMPARE(c.keyChanges[0].bar, 8);
        QCOMPARE(c.keyChanges[0].key.tonic, 7);
        // the last chord written is the new tonic; nothing changes key before the boundary
        QCOMPARE(c.chords.back().root, 7);
        Tick boundary = c.timeMap.barToTick(8);
        for (auto& ch : c.chords) if (ch.start < boundary - 4 * c.timeMap.ticksPerBar(0)) QVERIFY(ch.pitchClasses.size() >= 3);
        QVERIFY(!applyModulation(c, -1, {7, "major"}).ok());
    }

    // ---------- MG-028 ----------
    void tensionDistinguishesFunctions() {
        KeySignature C{0, "major"};
        double t = chordTension(parseChordSymbol("C").value(), C);
        double sd = chordTension(parseChordSymbol("F").value(), C);
        double d = chordTension(parseChordSymbol("G7").value(), C);
        double dim = chordTension(parseChordSymbol("Bdim7").value(), C);
        double chromatic = chordTension(parseChordSymbol("F#7").value(), C);
        QVERIFY(t < sd); QVERIFY(sd < d); QVERIFY(d <= dim); QVERIFY(chromatic > sd);
        for (double x : {t, sd, d, dim, chromatic}) QVERIFY(x >= 0.0 && x <= 1.0);
        std::vector<Chord> resolved = {parseChordSymbol("F").value(), parseChordSymbol("G7").value(), parseChordSymbol("C").value()};
        std::vector<Chord> open = {parseChordSymbol("C").value(), parseChordSymbol("F").value(), parseChordSymbol("G7").value()};
        QVERIFY(analyzeResolution(resolved, C).resolved);
        auto o = analyzeResolution(open, C);
        QVERIFY(!o.resolved);
        QCOMPARE(o.label, std::string("unresolved"));
        QCOMPARE(analyzeResolution(open, C, true).label, std::string("intentional-open"));
    }

    // ---------- MG-029 ----------
    void counterpointRules() {
        std::vector<int> cantus = {62, 65, 64, 62, 67, 65, 69, 67, 65, 64, 62};  // D dorian-style cantus
        KeySignature key{2, "dorian"};
        CounterpointOptions strict;
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            RandomStream rng(seed);
            auto cp = generateFirstSpecies(cantus, key, strict, rng);
            QVERIFY(cp.ok());
            QCOMPARE(cp.value().size(), cantus.size());
            QVERIFY(checkFirstSpecies(cantus, cp.value(), strict).empty());
        }
        // MG-029 FR-001: every note is in D dorian (the white keys), and over many lines contrary motion is more frequent than
        // similar motion (without the preference it is the other way round: about 47 of 100 moves).
        const std::set<int> whiteKeys = {0, 2, 4, 5, 7, 9, 11};
        int contrary = 0, similar = 0;
        for (std::uint64_t seed = 1; seed <= 200; ++seed) {
            RandomStream rng(seed);
            const auto cp = generateFirstSpecies(cantus, key, strict, rng);
            QVERIFY(cp.ok());
            for (std::size_t i = 0; i < cantus.size(); ++i) {
                QVERIFY(whiteKeys.count(cp.value()[i] % 12) == 1);
                if (i == 0) continue;
                const int motion = (cp.value()[i] - cp.value()[i - 1]) * (cantus[i] - cantus[i - 1]);
                contrary += motion < 0;
                similar += motion > 0;
            }
        }
        QVERIFY2(contrary > similar, qPrintable(QStringLiteral("contrary %1, similar %2").arg(contrary).arg(similar)));
        std::vector<int> cf = {60, 62, 64};
        std::vector<int> parallelFifths = {67, 69, 71};
        auto v = checkFirstSpecies(cf, parallelFifths, strict);
        QVERIFY(std::any_of(v.begin(), v.end(), [](auto& x) { return x.rule == "parallel-perfect"; }));
        CounterpointOptions freeMode; freeMode.strict = false;
        auto vf = checkFirstSpecies(cf, parallelFifths, freeMode);
        QVERIFY(std::none_of(vf.begin(), vf.end(), [](auto& x) { return x.rule == "parallel-perfect"; }));
        std::vector<int> dissonant = {61, 63, 66};
        auto vd = checkFirstSpecies(cf, dissonant, strict);
        QVERIFY(std::any_of(vd.begin(), vd.end(), [](auto& x) { return x.rule == "dissonance"; }));
        QVERIFY(isConsonant(7)); QVERIFY(isConsonant(16)); QVERIFY(!isConsonant(6)); QVERIFY(!isConsonant(2));
    }

    // ---------- MG-030 ----------
    void instrumentConstraints() {
        QVERIFY(instruments().size() >= 12);
        auto piano = findInstrument("acoustic_piano").value();
        QCOMPARE(piano.low, 21); QCOMPARE(piano.high, 108);
        auto flute = findInstrument("flute").value();
        QCOMPARE(flute.maxPolyphony, 1);
        Track t; t.role = TrackRole::Winds;
        t.notes = {{1, 0, 480, 40, 90}, {2, 0, 480, 72, 90}, {3, 480, 480, 110, 90, Articulation::Normal, true}};
        auto issues = checkInstrument(t, flute);
        auto has = [&](const char* r) { return std::any_of(issues.begin(), issues.end(), [&](auto& i) { return i.rule == r; }); };
        QVERIFY(has("range")); QVERIFY(has("polyphony"));
        int changed = fitToRange(t, flute);
        QCOMPARE(changed, 1);  // note 1 shifted; locked note 3 untouched
        QVERIFY(t.notes[0].pitch >= flute.low && t.notes[0].pitch <= flute.high);
        QCOMPARE(t.notes[0].pitch % 12, 40 % 12);
        QCOMPARE(t.notes[2].pitch, 110);
        for (auto r : {TrackRole::Drums, TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Pad, TrackRole::Strings,
                       TrackRole::Arpeggio, TrackRole::Guitar, TrackRole::Winds, TrackRole::Brass})
            QCOMPARE(defaultInstrumentFor(r).role, r);
        QVERIFY(findInstrument("clarinet").value().transposition == 2);
        QVERIFY(!findInstrument("theremin_xl").ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_theory, TestTheory)
#include "test_theory.moc"
