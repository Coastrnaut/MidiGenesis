// MG-031..MG-050 generator acceptance tests (written before the implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>

#include "midigenesis/core/validate.h"
#include "midigenesis/generators/generators.h"

using namespace mg;
using namespace mg::gen;

namespace {
Context ctxDminor(int bars = 8) {
    Context c;
    c.timeMap.setTempo(0, 128);
    c.key = {2, "minor"};
    const char* prog[] = {"i", "VI", "III", "VII"};
    for (int b = 0; b < bars; ++b) {
        auto ch = theory::romanToChord(prog[b % 4], c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = prog[b % 4];
        e.symbol = ch.symbol(true);
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        c.chords.push_back(e);
    }
    return c;
}
bool rotationEqual(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    std::string aa = a + a;
    return aa.find(b) != std::string::npos;
}
bool sortedByStart(const std::vector<Note>& v) {
    return std::is_sorted(v.begin(), v.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
}
}  // namespace

class TestGenerators : public QObject {
    Q_OBJECT
private slots:
    // MG-031
    void contours() {
        auto ctx = ctxDminor();
        for (auto [shape, sign] : {std::pair{Contour::Ascending, 1}, std::pair{Contour::Descending, -1}}) {
            for (std::uint64_t seed = 1; seed <= 10; ++seed) {
                RandomStream rng(seed);
                PhraseSpec s; s.contour = shape; s.bars = 4; s.restProbability = 0.1;
                auto p = generatePhrase(s, ctx, rng);
                QVERIFY(p.ok());
                QVERIFY(contourCorrelation(p.value()) * sign > 0.6);
                for (auto& n : p.value()) { QVERIFY(n.pitch >= s.low && n.pitch <= s.high); QVERIFY(n.end() <= ctx.barTick(4)); }
            }
        }
        // MG-031 FR-003: rests come by chance, but the first and the last position of the phrase always sound.
        for (std::uint64_t seed = 1; seed <= 50; ++seed) {
            RandomStream rng(seed);
            PhraseSpec s; s.bars = 2; s.notesPerBeat = 2; s.restProbability = 0.9;
            const auto p = generatePhrase(s, ctx, rng);
            QVERIFY(p.ok() && p.value().size() >= 2);
            QCOMPARE(p.value().front().start, Tick(0));
            QCOMPARE(p.value().back().start, ctx.barTick(2) - ctx.beatTicks(0) / 2);
            QVERIFY(p.value().size() < 16);  // 16 eighths: with nine rests in ten some are missing
        }
        RandomStream rng(3);
        PhraseSpec arch; arch.contour = Contour::Arch; arch.bars = 4; arch.restProbability = 0.0; arch.climaxPosition = 0.5;
        auto a = generatePhrase(arch, ctx, rng).value();
        auto peak = std::max_element(a.begin(), a.end(), [](const Note& x, const Note& y) { return x.pitch < y.pitch; });
        double rel = double(peak->start) / double(ctx.barTick(4));
        QVERIFY(rel > 0.25 && rel < 0.75);
        QVERIFY(a.front().pitch < peak->pitch && a.back().pitch < peak->pitch);
        PhraseSpec bad; bad.low = 70; bad.high = 60;
        QVERIFY(!generatePhrase(bad, ctx, rng).ok());
    }
    // MG-032 / MG-033
    void motifsDeterministicAndTransformed() {
        RandomStream a(42), b(42);
        auto m1 = makeMotif(a, 5, 480), m2 = makeMotif(b, 5, 480);
        QCOMPARE(m1.id, m2.id);
        QCOMPARE(m1.degrees, m2.degrees);
        QCOMPARE(m1.durations, m2.durations);
        RandomStream c(43);
        QVERIFY(makeMotif(c, 5, 480).id != m1.id);
        auto iv = motifIntervals(m1);
        auto inv = motifIntervals(invert(m1));
        for (std::size_t i = 0; i < iv.size(); ++i) QCOMPARE(inv[i], -iv[i]);
        auto ret = retrograde(m1);
        QCOMPARE(ret.degrees.front(), m1.degrees.back());
        QCOMPARE(ret.durations.front(), m1.durations.back());
        auto aug = augment(m1, 2);
        for (std::size_t i = 0; i < m1.durations.size(); ++i) QCOMPARE(aug.durations[i], m1.durations[i] * 2);
        QCOMPARE(motifIntervals(aug), iv);
        Motif even = m1; for (auto& d : even.durations) d = 480;
        auto dim = diminish(even, 2);
        QVERIFY(dim.ok());
        QCOMPARE(dim.value().durations.front(), Tick(240));
        Motif odd = m1; odd.durations[0] = 241;
        QVERIFY(!diminish(odd, 2).ok());
        auto tr = transpose(m1, 2);
        QCOMPARE(motifIntervals(tr), iv);
        QCOMPARE(tr.degrees[0], m1.degrees[0] + 2);
        auto seq = sequence(m1, 1, 3);
        QCOMPARE(seq.degrees.size(), m1.degrees.size() * 3);
        QCOMPARE(seq.degrees[m1.degrees.size()], m1.degrees[0] + 1);
        auto ctx = ctxDminor();
        auto notes = placeMotif(m1, 960, ctx, 62);
        QCOMPARE(notes.size(), m1.degrees.size());
        QCOMPARE(notes.front().start, Tick(960));
        for (auto& n : notes) { QCOMPARE(QString::fromStdString(n.motifId), QString::fromStdString(m1.id)); QVERIFY(theory::inScale(n.pitch, 2, ctx.scale())); }
    }
    // MG-034
    void phrasePairs() {
        auto ctx = ctxDminor();
        RandomStream rng(7);
        auto m = makeMotif(rng, 4, 480);
        for (auto type : {PhrasePair::CallResponse, PhrasePair::AntecedentConsequent, PhrasePair::QuestionAnswer}) {
            auto r = generatePhrasePair(type, m, 0, 2, ctx, 62, rng);
            QVERIFY(r.ok());
            QVERIFY(!r.value().first.empty() && !r.value().second.empty());
            QVERIFY(r.value().first.back().end() <= ctx.barTick(2));
            QVERIFY(r.value().second.front().start >= ctx.barTick(2));
            QVERIFY(r.value().second.back().end() <= ctx.barTick(4));
            QCOMPARE(r.value().secondEndDegree % 7, 0);                 // answers resolve to tonic
            QVERIFY(r.value().firstEndDegree % 7 != 0);                 // first phrase stays open
            // The played notes, not only the reported degrees: D minor, so D closes and the half cadence is on A.
            QCOMPARE(theory::pc(r.value().second.back().pitch), 2);
            QVERIFY(theory::pc(r.value().first.back().pitch) != 2);
            if (type == PhrasePair::AntecedentConsequent) QCOMPARE(theory::pc(r.value().first.back().pitch), 9);
            if (type == PhrasePair::AntecedentConsequent) QCOMPARE(((r.value().firstEndDegree % 7) + 7) % 7, 4);  // half cadence on 5th degree
        }
    }
    // MG-035
    void variationPreservesLocksAndSpan() {
        auto ctx = ctxDminor();
        RandomStream rng(9);
        PhraseSpec s; s.bars = 4; s.restProbability = 0;
        auto base = generatePhrase(s, ctx, rng).value();
        base[2].locked = true; base[5].locked = true;
        VariationOptions opt; opt.ornament = 0.5; opt.passing = 0.5; opt.neighbor = 0.5; opt.syncopation = 0.5; opt.octave = 0.3;
        auto v = vary(base, ctx, opt, rng);
        QVERIFY(v != base);
        for (int idx : {2, 5}) QVERIFY(std::find(v.begin(), v.end(), base[static_cast<std::size_t>(idx)]) != v.end());
        Tick b0 = base.front().start, b1 = 0, v0 = v.front().start, v1 = 0;
        for (auto& n : base) b1 = std::max(b1, n.end());
        for (auto& n : v) { v0 = std::min(v0, n.start); v1 = std::max(v1, n.end()); }
        QVERIFY(v0 >= b0 && v1 <= b1);
        for (auto& n : v) QVERIFY(theory::inScale(n.pitch, 2, ctx.scale()) || n.locked);
        RandomStream r1(1), r2(1);
        QCOMPARE(vary(base, ctx, opt, r1), vary(base, ctx, opt, r2));
    }
    // MG-036
    void constrainedSearch() {
        auto ctx = ctxDminor();
        RandomStream rng(11);
        SearchConstraints c; c.bars = 2; c.endPitchClass = 2;
        auto m = constrainedMelody(c, ctx, rng);
        QVERIFY(m.ok());
        QCOMPARE(theory::pc(m.value().back().pitch), 2);
        for (std::size_t i = 0; i < m.value().size(); ++i) {
            const auto& n = m.value()[i];
            QVERIFY(n.pitch >= c.low && n.pitch <= c.high);
            if (i) QVERIFY(std::abs(n.pitch - m.value()[i - 1].pitch) <= c.maxLeap);
            if (n.start % ctx.timeMap.ticksPerBar(0) == 0) {
                auto* ch = ctx.chordAt(n.start);
                QVERIFY(std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), theory::pc(n.pitch)) != ch->pitchClasses.end());
            }
        }
        SearchConstraints impossible = c; impossible.low = 61; impossible.high = 61; impossible.endPitchClass = 2;
        auto f = constrainedMelody(impossible, ctx, rng);
        QVERIFY(!f.ok());
        QCOMPARE(QString::fromStdString(f.error().code), QString("search.infeasible"));
    }
    // MG-037
    void markovCountsAndProvenance() {
        std::vector<TrainingSequence> corpus = {{{60, 62, 64, 62, 60}, "original"}, {{60, 62, 64, 65}, "original"}};
        auto m = trainMarkov(corpus, 1);
        QVERIFY(m.ok());
        // intervals: +2,+2,-2,-2 and +2,+2,+1 ; context {+2} -> {+2:2, -2:1, +1:1}
        auto& next = m.value().counts.at({2});
        QCOMPARE(next.at(2), 2);
        QCOMPARE(next.at(-2), 1);
        QCOMPARE(next.at(1), 1);
        RandomStream a(5), b(5);
        auto s1 = sampleMarkov(m.value(), 60, 16, 48, 84, a), s2 = sampleMarkov(m.value(), 60, 16, 48, 84, b);
        QCOMPARE(s1, s2);
        QCOMPARE(s1.size(), std::size_t(16));
        for (int p : s1) QVERIFY(p >= 48 && p <= 84);
        QVERIFY(!trainMarkov({{{60, 62}, "scraped:somewebsite"}}, 1).ok());
        QVERIFY(trainMarkov({{{60, 62, 63}, "approved:fixture-001"}}, 1).ok());
        QVERIFY(!trainMarkov(corpus, 0).ok());
    }
    // MG-038
    void euclideanToussaintFixtures() {
        const std::vector<std::tuple<int, int, std::string>> t = {
            {2, 3, "x.x"}, {3, 4, "x.xx"}, {2, 5, "x.x.."}, {3, 5, "x.x.x"}, {3, 7, "x.x.x.."}, {4, 7, "x.x.x.x"}, {4, 9, "x.x.x.x.."},
            {5, 9, "x.x.x.x.x"}, {5, 6, "x.xxxx"}, {5, 7, "x.xx.xx"}, {7, 8, "x.xxxxxx"}, {3, 8, "x..x..x."}, {5, 8, "x.xx.xx."},
            {4, 12, "x..x..x..x.."}, {5, 12, "x..x.x..x.x."}, {7, 12, "x.xx.x.xx.x."}, {5, 16, "x..x..x..x..x..."}, {7, 16, "x..x.x.x..x.x.x."}};
        for (auto& [k, n, ref] : t) {
            auto p = euclidean(k, n);
            QCOMPARE(int(std::count(p.begin(), p.end(), true)), k);
            QVERIFY2(rotationEqual(patternString(p), ref), (patternString(p) + " vs " + ref).c_str());
            QVERIFY(p[0]);
            // maximal evenness: inter-onset intervals differ by at most 1
            std::vector<int> onsets; for (int i = 0; i < n; ++i) if (p[static_cast<std::size_t>(i)]) onsets.push_back(i);
            std::vector<int> gaps; for (std::size_t i = 0; i < onsets.size(); ++i) gaps.push_back((onsets[(i + 1) % onsets.size()] - onsets[i] + n) % n == 0 ? n : (onsets[(i + 1) % onsets.size()] - onsets[i] + n) % n);
            QVERIFY(*std::max_element(gaps.begin(), gaps.end()) - *std::min_element(gaps.begin(), gaps.end()) <= 1);
        }
        auto r = euclidean(3, 8, 1);
        QCOMPARE(patternString(r), std::string(".x..x..x"));
        QCOMPARE(patternString(euclidean(0, 4)), std::string("...."));
        QCOMPARE(patternString(euclidean(4, 4)), std::string("xxxx"));
    }
    // MG-039
    void grooveOffsets() {
        auto ctx = ctxDminor();
        std::vector<Note> eighths;
        for (int i = 0; i < 16; ++i) eighths.push_back({StableId(i + 1), Tick(i * 240), 200, 60, 90});
        auto straight = applyGroove(eighths, findGroove("straight").value(), 1.0, ctx);
        QCOMPARE(straight, eighths);
        auto swung = applyGroove(eighths, findGroove("swing_8th").value(), 1.0, ctx);
        for (std::size_t i = 0; i < swung.size(); ++i) {
            if (i % 2 == 0) QCOMPARE(swung[i].start, eighths[i].start);   // on-beat untouched
            else QVERIFY(swung[i].start > eighths[i].start);               // off-beat delayed
            Tick barEnd = ctx.barTick(int(eighths[i].start / 1920) + 1);
            QVERIFY(swung[i].end() <= barEnd);
        }
        // 2:1 triplet swing: off-beat at 2/3 of the beat = 320 ticks after the beat
        QCOMPARE(swung[1].start, Tick(320));
        auto half = applyGroove(eighths, findGroove("swing_8th").value(), 0.0, ctx);
        QCOMPARE(half, eighths);
        QVERIFY(grooveTemplates().size() >= 5);
        QVERIFY(!findGroove("nope").ok());
    }
    // MG-040
    void polyrhythmExactTiming() {
        auto p = polyrhythm({3, 2}, 1920);
        QVERIFY(p.ok());
        QCOMPARE(p.value()[0].onsets, (std::vector<Tick>{0, 640, 1280}));
        QCOMPARE(p.value()[1].onsets, (std::vector<Tick>{0, 960}));
        auto q = polyrhythm({5, 4, 3}, 1920);
        QVERIFY(q.ok());
        for (auto& layer : q.value()) {
            QCOMPARE(layer.onsets.front(), Tick(0));                       // all layers align at the cycle start
            QCOMPARE(Tick(layer.onsets.size()) * (1920 / layer.pulses), Tick(1920));
        }
        auto bad = polyrhythm({7}, 1920);                                  // 1920 not divisible by 7 -> exact timing impossible
        QVERIFY(!bad.ok());
        auto add = additiveMeter({2, 2, 3}, 240);
        QCOMPARE(add.value(), (std::vector<Tick>{0, 480, 960}));
        QVERIFY(!additiveMeter({2, 0}, 240).ok());
    }
    // MG-041
    void drums() {
        auto ctx = ctxDminor();
        for (const auto& style : drumStyles()) {
            RandomStream rng(13);
            DrumSpec s; s.style = style; s.bars = 4;
            auto d = generateDrums(s, ctx, rng);
            QVERIFY2(d.ok(), style.c_str());
            std::set<int> allowed = {gm::Kick, gm::Snare, gm::Clap, gm::ClosedHat, gm::PedalHat, gm::OpenHat, gm::LowTom, gm::MidTom, gm::HighTom, gm::Crash, gm::Ride};
            bool fillInLastBar = false;
            for (auto& n : d.value()) {
                QVERIFY2(allowed.count(n.pitch), style.c_str());
                QVERIFY(n.duration > 0 && n.duration <= 240);
                QVERIFY(n.end() <= ctx.barTick(4));
                if (n.start >= ctx.barTick(3) && (n.pitch == gm::LowTom || n.pitch == gm::MidTom || n.pitch == gm::HighTom)) fillInLastBar = true;
            }
            QVERIFY2(fillInLastBar, style.c_str());
            // The fill is the end of the last bar: toms only in its second half, and it plays up to the last sixteenth.
            auto isTom = [](const Note& n) { return n.pitch == gm::LowTom || n.pitch == gm::MidTom || n.pitch == gm::HighTom; };
            for (auto& n : d.value()) QVERIFY2(!isTom(n) || n.start >= ctx.barTick(3) + 960, style.c_str());
            QVERIFY2(std::any_of(d.value().begin(), d.value().end(), [&](auto& n) { return n.start == ctx.barTick(4) - 120; }), style.c_str());
            // Not asked for: no fill, and the pattern keeps playing in that half bar.
            RandomStream plainRng(13);
            DrumSpec plain = s; plain.fillAtEnd = false;
            auto p = generateDrums(plain, ctx, plainRng);
            QVERIFY2(p.ok(), style.c_str());
            QVERIFY2(std::none_of(p.value().begin(), p.value().end(), isTom), style.c_str());
            QVERIFY2(std::any_of(p.value().begin(), p.value().end(), [&](auto& n) { return n.start >= ctx.barTick(3) + 960; }), style.c_str());
        }
        RandomStream rng(1);
        DrumSpec fof; fof.style = "four_on_floor"; fof.bars = 2; fof.fillAtEnd = false;
        auto d = generateDrums(fof, ctx, rng).value();
        int kicks = int(std::count_if(d.begin(), d.end(), [](auto& n) { return n.pitch == gm::Kick && n.start % 480 == 0; }));
        QVERIFY(kicks >= 8);
        DrumSpec bad; bad.style = "unknown";
        QVERIFY(!generateDrums(bad, ctx, rng).ok());
    }
    // MG-042
    void bassFollowsHarmony() {
        auto ctx = ctxDminor();
        for (const auto& style : bassStyles()) {
            RandomStream rng(17);
            BassSpec s; s.style = style; s.bars = 4;
            auto b = generateBass(s, ctx, rng);
            QVERIFY2(b.ok(), style.c_str());
            QVERIFY(!b.value().empty());
            for (std::size_t i = 0; i < b.value().size(); ++i) {
                const auto& n = b.value()[i];
                QVERIFY(n.pitch >= s.low && n.pitch <= s.high);
                if (i) QVERIFY(std::abs(n.pitch - b.value()[i - 1].pitch) <= s.maxLeap);
                if (n.start % 1920 == 0) {
                    auto* ch = ctx.chordAt(n.start);
                    QVERIFY2(theory::pc(n.pitch) == ch->root || style == "pedal", style.c_str());
                }
            }
        }
    }
    // MG-043
    void arpeggiatorExactOrder() {
        Context ctx;
        auto ch = theory::parseChordSymbol("C").value();
        ctx.chords.push_back({0, 1920, "C", "I", 0, ch.pitchClasses(), -1, false});
        RandomStream rng(1);
        ArpSpec up; up.pattern = "up"; up.bars = 1; up.notesPerBeat = 2; up.gate = 0.5; up.basePitch = 60;
        auto a = generateArpeggio(up, ctx, rng).value();
        std::vector<int> pitches; for (auto& n : a) pitches.push_back(n.pitch);
        QCOMPARE(pitches, (std::vector<int>{60, 64, 67, 60, 64, 67, 60, 64}));
        QCOMPARE(a[1].start, Tick(240));
        QCOMPARE(a[0].duration, Tick(120));
        ArpSpec ud = up; ud.pattern = "updown";
        pitches.clear(); auto udNotes = generateArpeggio(ud, ctx, rng).value(); for (auto& n : udNotes) pitches.push_back(n.pitch);
        QCOMPARE(pitches, (std::vector<int>{60, 64, 67, 64, 60, 64, 67, 64}));
        ArpSpec down = up; down.pattern = "down";
        pitches.clear(); auto downNotes = generateArpeggio(down, ctx, rng).value(); for (auto& n : downNotes) pitches.push_back(n.pitch);
        QCOMPARE(pitches, (std::vector<int>{67, 64, 60, 67, 64, 60, 67, 64}));
        // FR-003: the chord changes to F on the fourth step, inside a beat; that step already plays F, A, C.
        Context two;
        auto f = theory::parseChordSymbol("F").value();
        two.chords.push_back({0, 720, "C", "I", 0, ch.pitchClasses(), -1, false});
        two.chords.push_back({720, 1200, "F", "IV", 5, f.pitchClasses(), -1, false});
        pitches.clear(); auto changing = generateArpeggio(up, two, rng).value(); for (auto& n : changing) pitches.push_back(n.pitch);
        QCOMPARE(pitches, (std::vector<int>{60, 64, 67, 65, 69, 72, 65, 69}));
        for (const auto& p : arpPatterns()) { ArpSpec s = up; s.pattern = p; QVERIFY2(generateArpeggio(s, ctx, rng).ok(), p.c_str()); }
        ArpSpec badGate = up; badGate.gate = 1.5;
        QVERIFY(!generateArpeggio(badGate, ctx, rng).ok());
    }
    // MG-044
    void accompanimentFits() {
        auto ctx = ctxDminor();
        for (const auto& style : compStyles()) {
            RandomStream rng(19);
            CompSpec s; s.style = style; s.bars = 4;
            auto a = generateAccompaniment(s, ctx, rng);
            QVERIFY2(a.ok(), style.c_str());
            for (auto& n : a.value()) {
                QVERIFY(n.pitch >= s.low && n.pitch <= s.high);
                auto* ch = ctx.chordAt(n.start);
                QVERIFY(n.end() <= ch->start + ch->duration);  // never sustains into the next chord
                QVERIFY(std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), theory::pc(n.pitch)) != ch->pitchClasses.end());
            }
        }
    }
    // MG-045
    void padsContinuousAndBounded() {
        auto ctx = ctxDminor();
        RandomStream rng(23);
        PadSpec s; s.bars = 8; s.sparseLayer = 0.5;
        auto p = generatePad(s, ctx, rng).value();
        for (int b = 0; b < 8; ++b) {  // every beat covered by at least one sounding note
            for (int beat = 0; beat < 4; ++beat) {
                Tick t = ctx.barTick(b) + beat * 480;
                int sounding = int(std::count_if(p.begin(), p.end(), [&](auto& n) { return n.start <= t && n.end() > t; }));
                QVERIFY(sounding >= 1);
                QVERIFY(sounding <= s.maxSimultaneous);
            }
        }
        for (auto& n : p) QVERIFY(n.pitch >= s.low && n.pitch <= s.high);
    }
    // MG-046
    void orchestrationAvoidsClashes() {
        Composition c;
        Track a; a.id = c.allocateId(); a.role = TrackRole::Lead; a.channel = 0;
        Track b; b.id = c.allocateId(); b.role = TrackRole::Pad; b.channel = 1;
        for (int i = 0; i < 8; ++i) { a.notes.push_back({c.allocateId(), i * 480, 480, 72, 90}); b.notes.push_back({c.allocateId(), i * 480, 480, 72, 70}); }
        std::vector<Track> tracks = {a, b};
        QCOMPARE(findClashes(tracks).clashes, 8);
        orchestrate(tracks, defaultLanes(), c.timeMap);
        QCOMPARE(findClashes(tracks).clashes, 0);
        QCOMPARE(tracks[0].role, TrackRole::Lead);
        QCOMPARE(tracks[1].role, TrackRole::Pad);
        Track locked = a; locked.notes[0].locked = true; locked.notes[0].pitch = 20;
        std::vector<Track> t2 = {locked};
        orchestrate(t2, defaultLanes(), c.timeMap);
        QCOMPARE(t2[0].notes[0].pitch, 20);
        auto dbl = doubleTrack(a, -1, TrackRole::Strings, c.allocateId(), c);
        QCOMPARE(dbl.notes.size(), a.notes.size());
        QCOMPARE(dbl.notes[0].pitch, 60);
        QVERIFY(dbl.notes[0].id != a.notes[0].id);
    }
    // MG-047
    void sectionPlanning() {
        auto f = formTemplate("progressive_trance");
        QVERIFY(f.ok());
        int total = 0; for (auto& s : f.value()) total += s.bars;
        QCOMPARE(total, 160);
        QCOMPARE(f.value().size(), std::size_t(6));
        QCOMPARE(f.value()[0].bars, 16); QCOMPARE(f.value()[1].bars, 32); QCOMPARE(f.value()[2].bars, 32);
        QCOMPARE(f.value()[3].bars, 16); QCOMPARE(f.value()[4].bars, 48); QCOMPARE(f.value()[5].bars, 16);
        Composition c;
        QVERIFY(planSections(c, f.value()).ok());
        QCOMPARE(c.sections.back().startBar + c.sections.back().bars, 160);
        QCOMPARE(c.totalBars(), 160);
        auto custom = parseForm("intro:4,verse:8,chorus:8,outro:4");
        QVERIFY(custom.ok());
        QCOMPARE(custom.value()[2].label, std::string("chorus"));
        QVERIFY(!parseForm("intro:0").ok());
        QVERIFY(!parseForm("intro").ok());
        Composition locked;
        locked.sections = {{"intro", "intro", 0, 8, 0.2, 0.2, true}};
        QVERIFY(planSections(locked, custom.value()).ok());
        QCOMPARE(locked.sections[0].bars, 8);   // locked section preserved
        QVERIFY(locked.sections[0].locked);
        for (std::size_t i = 1; i < locked.sections.size(); ++i) QCOMPARE(locked.sections[i].startBar, locked.sections[i - 1].startBar + locked.sections[i - 1].bars);
        QVERIFY(formTemplates().size() >= 6);
    }
    // MG-048
    void transitionsStayInWindow() {
        auto ctx = ctxDminor(16);
        for (const char* kind : {"fill", "pickup", "riser", "bridge"}) {
            RandomStream rng(29);
            TransitionSpec s; s.kind = kind; s.boundaryBar = 8; s.windowBeats = 4;
            auto t = generateTransition(s, ctx, {9, "minor"}, rng);
            QVERIFY2(t.ok(), kind);
            QVERIFY(!t.value().empty());
            Tick w0 = ctx.barTick(8) - 4 * 480, w1 = ctx.barTick(8);
            for (auto& n : t.value()) QVERIFY2(n.start >= w0 && n.end() <= w1, kind);
            // FR-002: the bridge out of D minor holds the dominant seventh of the next key, A minor: E, G sharp, B, D.
            if (s.kind == "bridge") {
                std::set<int> heard;
                for (auto& n : t.value()) heard.insert(theory::pc(n.pitch));
                QCOMPARE(heard, (std::set<int>{2, 4, 8, 11}));
            }
        }
        TransitionSpec bad; bad.kind = "warp";
        RandomStream rng(1);
        QVERIFY(!generateTransition(bad, ctx, {2, "minor"}, rng).ok());
    }
    // MG-049
    void themeRecurrence() {
        auto ctx = ctxDminor(64);
        std::vector<Section> secs = {{"intro", "intro", 0, 8, .2, .2, false}, {"theme", "chorus", 8, 16, .8, .6, false},
                                     {"breakdown", "breakdown", 24, 8, .3, .3, false}, {"climax", "climax", 32, 16, 1, .8, false}};
        RandomStream rng(31);
        auto theme = makeMotif(rng, 6, 480, "theme");
        auto r = recurTheme(theme, secs, {"theme", "breakdown", "climax"}, ctx, 62, rng);
        QVERIFY(r.ok());
        QCOMPARE(r.value().instances.size(), std::size_t(3));
        std::set<std::string> transforms;
        for (auto& inst : r.value().instances) transforms.insert(inst.transform);
        QVERIFY(transforms.size() >= 2);  // varied recurrence
        for (auto& n : r.value().notes) QCOMPARE(QString::fromStdString(n.motifId), QString::fromStdString(theme.id));
        auto iv = motifIntervals(theme);
        QVERIFY(motifSimilarity(iv, placeMotif(theme, 0, ctx, 62)) > 0.99);
        std::vector<Note> randomNotes;
        RandomStream rr(99);
        for (int i = 0; i < 12; ++i) randomNotes.push_back({StableId(i + 1), Tick(i * 480), 400, rr.range(50, 80), 80});
        QVERIFY(motifSimilarity(iv, randomNotes) < motifSimilarity(iv, r.value().notes));
        QVERIFY(!recurTheme(theme, secs, {"missing"}, ctx, 62, rng).ok());
    }
    // MG-050
    void humanizationBoundedRepeatableIdentity() {
        auto ctx = ctxDminor();
        RandomStream g(37);
        PhraseSpec s; s.bars = 4; s.restProbability = 0;
        auto notes = generatePhrase(s, ctx, g).value();
        HumanizeOptions zero; zero.timing = 0; zero.velocity = 0; zero.gate = 0; zero.phraseArc = 0;
        RandomStream r0(1);
        QCOMPARE(humanize(notes, zero, ctx.timeMap, r0), notes);
        HumanizeOptions opt;
        RandomStream a(5), b(5);
        auto h1 = humanize(notes, opt, ctx.timeMap, a), h2 = humanize(notes, opt, ctx.timeMap, b);
        QCOMPARE(h1, h2);
        QVERIFY(h1 != notes);
        QVERIFY(sortedByStart(h1));
        for (std::size_t i = 0; i < notes.size(); ++i) {
            QVERIFY(std::abs(h1[i].start - notes[i].start) <= opt.maxOffsetTicks);
            QVERIFY(h1[i].velocity >= 1 && h1[i].velocity <= 127);
            QVERIFY(h1[i].duration > 0);
            QCOMPARE(h1[i].pitch, notes[i].pitch);
        }
        // correlated microtiming: consecutive offsets are closer than independent jitter would give
        double diffSum = 0, absSum = 0;
        for (std::size_t i = 1; i < notes.size(); ++i) {
            Tick o1 = h1[i].start - notes[i].start, o0 = h1[i - 1].start - notes[i - 1].start;
            diffSum += std::abs(double(o1 - o0)); absSum += std::abs(double(o1));
        }
        QVERIFY(diffSum < 1.2 * absSum + 1);
    }
};

MG_QTEST_GUILESS_MAIN(test_generators, TestGenerators)
#include "test_generators.moc"
