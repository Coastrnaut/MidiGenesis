// MG-1063 (the refactor plan F18-a) rhythm guide, guided bass bi_kick_guided/1, swing and the kick/bass relationship:
// hand tick tables (480 PPQ), hand kick fixtures, planted displaced accent, energy/space controls, the opt-in
// coordinated song route and the default-route parity hashes pinned on this branch before song.cpp was edited.
// Qt-free, offline. Usage: rhythm_guide_check [swing|guide|guided|relation|energy|coordinated|coordinated_groove|parity|--print-baseline]
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/rhythm_relationship.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::gen;

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

// ---------------- default-route parity (FR-008, SC-004) ----------------
struct Pin { const char* preset; std::uint64_t seed; const char* sha; };
// Captured with `rhythm_guide_check --print-baseline` on round8/mg-1063-1067-rhythm before src/generators/song.cpp was
// edited (specs/1063-mg-1063-rhythm-guide-swing-accents/evidence/baseline.txt).
const Pin kPins[] = {
    {"synthwave", 1, "e4359c2ef3f5d8da62424b65981c8939dadc65291eef2cd651f633c6eaf00869"}, {"synthwave", 7, "ed6db45b3db370c90c12ab55a144229c20cc36606c6ee775d7f9d087e6ec1452"},
    {"progressive_trance", 1, "ec6225cd8d59440a7178927db29d86609733a0c8e0c2513fa8d7904b3e8ec7ef"}, {"progressive_trance", 7, "c50e980fb64e0d0bf5098f5d52183d063d5f64c59eebc5d0f6ca64bf7bd764f0"},
    {"techno", 1, "d8ddcb2d7a0325bb11e9953506fb3d8e3a62f5db2a4b4c2f9a2fb712af347f39"}, {"techno", 7, "105c8668d12efcb4b9b574634b75588765f13356da144724be38b67b33743878"},
    {"jazz", 1, "96a16abcb0ecafd2090f055b995f832b55ae61e8e3becf0569e4a6a3bdf716d2"}, {"jazz", 7, "73d9bb8b6b0c5f7897cd57212421145e4d3670bdafc95e532a1884b85697acb8"},
    {"progressive_rock", 1, "8490ad3d0eba573ca2173a72b89bd2bd23e40507aa7b77a9019fb408e491bc11"}, {"progressive_rock", 7, "6d46014568c3d1cce6faa6d96ef8b760304e42ff9663498cc5b59de1ce76c52f"},
};

// MG-3844 FR-001: the pins hold for the earlier theme rule. Of these songs only the ones below have a theme statement in a
// section below its track's entry energy; a new song leaves that statement out.
const Pin kThemeEntryPins[] = {
    {"techno", 1, "f3a62a14f383ffdbb813b6d32beef0896be412531a6bb3a8ad65c9941b8fde3b"},
    {"techno", 7, "1b960dd22f2c6ea52b7bf320c4146a7456d09b94e646a7555ed0f2cd8ff0e067"},
    {"progressive_trance", 1, "c4fb82931b420afed3cc0ea17f4a0af3d1c59636ddc67070639af8f1ec1e9791"},
    {"progressive_trance", 7, "7ef1957ee7788f8f0d3f412c1ef2457a281e540b58ecb3b231a4e3add9de16ab"},
};

std::string defaultSha(const char* preset, std::uint64_t seed, bool earlierThemeRule) {
    ComposeRequest r;
    r.preset = preset;
    r.seed = seed;
    r.themeBelowEntryEnergy = earlierThemeRule;
    auto c = composeSong(r);
    return c ? smfSha(c.value()) : std::string("error:") + c.error().code;
}

int printBaseline() {
    for (const auto& p : kPins) std::printf("%s %llu %s\n", p.preset, static_cast<unsigned long long>(p.seed), defaultSha(p.preset, p.seed, true).c_str());
    return 0;
}

int caseParity() {
    int unexpected = 0;
    for (const auto& p : kPins) {
        const std::string got = defaultSha(p.preset, p.seed, true);
        if (got != p.sha) {
            std::fprintf(stderr, "parity: %s seed %llu: %s != pinned %s\n", p.preset, static_cast<unsigned long long>(p.seed), got.c_str(), p.sha);
            return 1;
        }
        const std::string now = defaultSha(p.preset, p.seed, false);
        const char* expected = p.sha;
        for (const auto& t : kThemeEntryPins)
            if (p.preset == std::string(t.preset) && p.seed == t.seed) expected = t.sha;
        if (now != expected) {
            std::fprintf(stderr, "parity: %s seed %llu, new theme rule: %s\n", p.preset, static_cast<unsigned long long>(p.seed), now.c_str());
            ++unexpected;
        }
        ComposeRequest off;  // the flag set explicitly to false takes the same route
        off.preset = p.preset;
        off.seed = p.seed;
        off.coordinatedKickBass = false;
        auto c = composeSong(off);
        CHECK(c && smfSha(c.value()) == now);
    }
    return unexpected == 0 ? 0 : 1;
}

// ---------------- swing (AC01) ----------------
Note nt(Tick s, Tick d, int p = 60, int v = 90) { return Note{0, s, d, p, v}; }

int caseSwing() {
    TimeMap tm(480);
    const std::vector<Note> eighths = {nt(0, 240), nt(240, 240), nt(480, 240), nt(720, 240)};
    auto s = swingNotes(eighths, tm, 2.0 / 3.0);
    CHECK(s);
    // Hand table: 0 / 240 / 480 / 720 -> 0 / 320 / 480 / 800; moved notes keep their end (480, 960).
    const Tick wantStart[] = {0, 320, 480, 800}, wantDur[] = {240, 160, 240, 160};
    CHECK(s.value().size() == 4);
    for (std::size_t i = 0; i < 4; ++i) CHECK(s.value()[i].start == wantStart[i] && s.value()[i].duration == wantDur[i]);
    auto s6 = swingNotes(eighths, tm, 0.6);  // 480 x 0.6 = 288
    CHECK(s6 && s6.value()[1].start == 288 && s6.value()[3].start == 768);
    auto st = swingNotes(eighths, tm, 0.5);  // straight = identity
    CHECK(st && st.value()[1].start == 240 && st.value()[3].start == 720);
    // A short note whose end is before the new start keeps its duration.
    auto sh = swingNotes({nt(240, 50)}, tm, 2.0 / 3.0);
    CHECK(sh && sh.value()[0].start == 320 && sh.value()[0].duration == 50);
    // Off-grid onsets are unchanged.
    auto og = swingNotes({nt(120, 60), nt(250, 60)}, tm, 2.0 / 3.0);
    CHECK(og && og.value()[0].start == 120 && og.value()[1].start == 250);
    // Refusals.
    auto r1 = swingNotes(eighths, tm, 0.49);
    CHECK(!r1 && r1.error().code == "rhythm.swing_ratio");
    auto r2 = swingNotes(eighths, tm, 0.76);
    CHECK(!r2 && r2.error().code == "rhythm.swing_ratio");
    auto r3 = swingNotes({nt(-1, 10)}, tm, 0.6);
    CHECK(!r3 && r3.error().code == "rhythm.bad_tick");
    // Planted wrong conversion (the eighth taken as the beat): its onsets differ from the hand table.
    std::vector<Tick> wrong;
    for (const auto& n : eighths) {
        const Tick beat = 240, pos = n.start % beat;
        wrong.push_back(pos == beat / 2 ? n.start - pos + static_cast<Tick>(beat * 2 / 3) : n.start);
    }
    bool differs = false;
    for (std::size_t i = 0; i < 4; ++i) differs = differs || wrong[i] != wantStart[i];
    CHECK(differs);
    // 6/8: the beat is the eighth (240); its off-beat sixteenth (120) moves to round(240 x 2/3) = 160.
    TimeMap six(480);
    six.setMeter(0, 6, 8);
    auto s68 = swingNotes({nt(0, 120), nt(120, 120)}, six, 2.0 / 3.0);
    CHECK(s68 && s68.value()[1].start == 160);
    return 0;
}

// ---------------- hand kick fixture ----------------
ChordEvent chord(Tick start, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = 1920;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}

StrategyInput bassInput() {
    StrategyInput in;
    in.ctx.key = KeySignature{0, "major"};
    in.ctx.chords = {chord(0, 0, {0, 4, 7}), chord(1920, 7, {7, 11, 2})};
    in.role = TrackRole::Bass;
    in.startBar = 0;
    in.bars = 2;
    in.low = 28;
    in.high = 55;
    return in;
}

// Two 4/4 bars: kicks on beats 1 and 3 (v110/105) and a ghost kick at beat 4.5 of bar 1 (v70, not an accent).
std::vector<Note> kicks() { return {nt(0, 120, 36, 110), nt(960, 120, 36, 105), nt(1680, 120, 36, 70), nt(1920, 120, 36, 110), nt(2880, 120, 36, 105)}; }

std::set<Tick> onsetsOf(const std::vector<Note>& v) {
    std::set<Tick> s;
    for (const auto& n : v) s.insert(n.start);
    return s;
}

bool wellFormed(const std::vector<Note>& v, Tick a, Tick b, int lo, int hi) {
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& n = v[i];
        if (n.start < a || n.start >= b || n.duration < 1 || n.start + n.duration > b || n.pitch < lo || n.pitch > hi) return false;
        if (n.velocity < 1 || n.velocity > 127) return false;
        if (i + 1 < v.size() && (v[i + 1].start <= n.start || n.start + n.duration > v[i + 1].start)) return false;
    }
    return true;
}

int caseGuide() {
    TimeMap tm(480);
    auto g = makeRhythmGuide(kicks(), tm, 0, 3840);
    CHECK(g);
    CHECK(g.value().onsets.size() == 5);
    const bool wantAccent[] = {true, true, false, true, true};
    for (std::size_t i = 0; i < 5; ++i) CHECK(g.value().onsets[i].accent == wantAccent[i]);
    // A loud off-beat kick is an accent; a snare is ignored; a duplicate tick keeps the loudest velocity.
    auto g2 = makeRhythmGuide({nt(240, 60, 35, 101), nt(480, 60, 38, 120), nt(240, 60, 36, 80)}, tm, 0, 1920);
    CHECK(g2 && g2.value().onsets.size() == 1 && g2.value().onsets[0].accent && g2.value().onsets[0].velocity == 101);
    auto e1 = makeRhythmGuide(kicks(), tm, 100, 100);
    CHECK(!e1 && e1.error().code == "rhythm_guide.bad_span");
    auto e2 = makeRhythmGuide({nt(-5, 10, 36)}, tm, 0, 1920);
    CHECK(!e2 && e2.error().code == "rhythm_guide.bad_tick");
    auto e3 = makeRhythmGuide({nt(0, 10, 38)}, tm, 0, 1920);
    CHECK(!e3 && e3.error().code == "rhythm_guide.empty");
    auto e4 = makeRhythmGuide(kicks(), tm, 4000, 5000);  // no kick inside the span
    CHECK(!e4 && e4.error().code == "rhythm_guide.empty");
    // Guided-bass refusals.
    RandomStream rng(5);
    auto in = bassInput();
    auto bad = guidedBass(g.value(), in, GuidedBassControls{1.5, 0.2}, rng);
    CHECK(!bad && bad.error().code == "rhythm_guide.bad_control");
    auto bad2 = guidedBass(g.value(), in, GuidedBassControls{0.5, -0.1}, rng);
    CHECK(!bad2 && bad2.error().code == "rhythm_guide.bad_control");
    auto oneBar = in;
    oneBar.bars = 1;
    auto g1 = makeRhythmGuide(kicks(), tm, 0, 1920);
    CHECK(g1);
    auto inf = guidedBass(g1.value(), oneBar, {}, rng);
    CHECK(!inf && inf.error().code == "bass_interaction.infeasible");
    auto narrow = in;
    narrow.high = narrow.low + 14;
    auto inf2 = guidedBass(g.value(), narrow, {}, rng);
    CHECK(!inf2 && inf2.error().code == "bass_interaction.infeasible");
    auto mism = guidedBass(g1.value(), in, {}, rng);
    CHECK(!mism && mism.error().code == "rhythm_guide.span_mismatch");
    return 0;
}

int caseGuided() {
    TimeMap tm(480);
    auto in = bassInput();
    auto g = makeRhythmGuide(kicks(), tm, 0, 3840).value();
    RandomStream r1(11), r2(11);
    auto b = guidedBass(g, in, {}, r1);
    CHECK(b);
    const auto& bass = b.value();
    CHECK(wellFormed(bass, 0, 3840, 28, 55));
    const auto bo = onsetsOf(bass), ko = onsetsOf(kicks());
    for (Tick accent : {0, 960, 1920, 2880}) CHECK(bo.count(accent));  // shared accents
    for (const auto& n : bass)
        if (n.start == 0 || n.start == 1920) CHECK(n.pitch % 12 == (n.start == 0 ? 0 : 7));  // chord root on the downbeats
    for (int bar = 0; bar < 2; ++bar) {  // at least one complementary off-beat eighth per bar
        int comp = 0;
        for (Tick t : bo)
            if (t >= bar * 1920 && t < (bar + 1) * 1920 && t % 480 == 240 && !ko.count(t)) ++comp;
        CHECK(comp >= 1);
    }
    CHECK(bo != ko);  // not identical by default
    auto again = guidedBass(g, in, {}, r2);
    CHECK(again && again.value() == bass);  // deterministic
    // Local response: an added accented kick at bar 2 beat 2 (2400) changes only bar-2 events.
    auto k2 = kicks();
    k2.push_back(nt(2400, 120, 36, 105));
    std::sort(k2.begin(), k2.end(), [](const Note& a, const Note& c) { return a.start < c.start; });
    RandomStream r3(11);
    auto b2 = guidedBass(makeRhythmGuide(k2, tm, 0, 3840).value(), in, {}, r3);
    CHECK(b2);
    std::vector<Note> bar1a, bar1b;
    for (const auto& n : bass) if (n.start < 1920) bar1a.push_back(n);
    for (const auto& n : b2.value()) if (n.start < 1920) bar1b.push_back(n);
    CHECK(bar1a == bar1b);
    CHECK(onsetsOf(b2.value()).count(2400) && !bo.count(2400));
    // Edge cases: a kick on the last tick of the span and two kicks 60 ticks apart.
    auto edge = makeRhythmGuide({nt(0, 30, 36, 110), nt(60, 30, 36, 110), nt(1920, 30, 36, 110), nt(3839, 1, 36, 80)}, tm, 0, 3840);
    CHECK(edge);
    RandomStream r4(3);
    auto be = guidedBass(edge.value(), in, GuidedBassControls{0.5, 0.0}, r4);
    CHECK(be && wellFormed(be.value(), 0, 3840, 28, 55));
    const auto beo = onsetsOf(be.value());
    CHECK(beo.count(0) && beo.count(60) && beo.count(3839));
    CHECK(be.value().front().duration <= 60 && be.value().back().start == 3839 && be.value().back().duration == 1);
    // The guide is not changed by the operation.
    CHECK(g.onsets.size() == 5);
    return 0;
}

// ---------------- relationship (AC02) ----------------
Composition pair(const std::vector<Note>& kick, const std::vector<Note>& bass) {
    Composition c;
    Track d;
    d.name = "Drums";
    d.role = TrackRole::Drums;
    d.channel = 9;
    d.notes = kick;
    Track b;
    b.name = "Bass";
    b.role = TrackRole::Bass;
    b.channel = 1;
    b.notes = bass;
    c.tracks = {d, b};
    StableId id = 1;
    for (auto& t : c.tracks) {
        t.id = id++;
        for (auto& n : t.notes) n.id = id++;
    }
    return c;
}

int caseRelation() {
    const std::vector<Note> k = {nt(0, 60, 36, 110), nt(960, 60, 36, 110), nt(1920, 60, 36, 110), nt(2880, 60, 36, 110)};
    // Bass: shared at 0, 1920, 2880; the accent at 960 is displaced by 1 tick (961); one complementary off-beat (2160).
    const std::vector<Note> b = {nt(0, 400, 36), nt(961, 400, 38), nt(1920, 200, 43), nt(2160, 200, 45), nt(2880, 400, 43)};
    auto c = pair(k, b);
    auto r = analysis::kickBassRelationship(c, 0, 1, 0, 3840);
    CHECK(r.kickOnsets == 4 && r.kickAccents == 4 && r.bassOnsets == 5);
    CHECK(r.shared == 3 && r.complementary == 2 && !r.identical);
    CHECK(r.findings.size() == 1);
    const auto& f = r.findings[0];
    CHECK(f.code == "rhythm.accent_displaced" && f.severity == analysis::FindingSeverity::Hard);
    CHECK(f.status == analysis::FindingStatus::Violated);
    CHECK(f.location.startTick == 960 && f.location.track == 1);
    CHECK(f.extra["distance_ticks"].asInt() == 1);
    // A bass exactly on the accent: no displaced finding.
    auto fixedB = b;
    fixedB[1].start = 960;
    auto r2 = analysis::kickBassRelationship(pair(k, fixedB), 0, 1, 0, 3840);
    CHECK(r2.findings.empty() && r2.shared == 4);
    // Identical rhythms: one advisory finding.
    auto r3 = analysis::kickBassRelationship(pair(k, k), 0, 1, 0, 3840);
    CHECK(r3.identical && r3.findings.size() == 1 && r3.findings[0].code == "rhythm.identical_rhythm");
    CHECK(r3.findings[0].severity == analysis::FindingSeverity::Advisory);
    // Empty bass: zero counts, no failure.
    auto r4 = analysis::kickBassRelationship(pair(k, {}), 0, 1, 0, 3840);
    CHECK(r4.bassOnsets == 0 && r4.shared == 0);
    // Paired MIDI (technical evidence only): the guided bass against the hand kicks.
    RandomStream rng(11);
    auto gb = guidedBass(makeRhythmGuide(kicks(), TimeMap(480), 0, 3840).value(), bassInput(), {}, rng).value();
    auto paired = pair(kicks(), gb);
    auto rp = analysis::kickBassRelationship(paired, 0, 1, 0, 3840);
    CHECK(rp.findings.empty() && rp.shared >= 4 && rp.complementary >= 2);
    std::printf("paired kick/bass SMF sha256 %s (shared %d, complementary %d)\n", smfSha(paired).c_str(), rp.shared, rp.complementary);
    return 0;
}

// ---------------- energy / space (AC05) ----------------
int caseEnergy() {
    TimeMap tm(480);
    const auto in = bassInput();
    const auto kick = kicks();
    const auto g = makeRhythmGuide(kick, tm, 0, 3840).value();
    RandomStream ra(21), rb(21);
    auto restrained = guidedBass(g, in, GuidedBassControls{0.2, 0.6}, ra);
    auto driving = guidedBass(g, in, GuidedBassControls{0.9, 0.0}, rb);
    CHECK(restrained && driving);
    auto mean = [](const std::vector<Note>& v) {
        double s = 0;
        for (const auto& n : v) s += n.velocity;
        return v.empty() ? 0.0 : s / static_cast<double>(v.size());
    };
    std::printf("energy/space: restrained %zu notes mean velocity %.2f; driving %zu notes mean velocity %.2f\n", restrained.value().size(),
                mean(restrained.value()), driving.value().size(), mean(driving.value()));
    CHECK(driving.value().size() > restrained.value().size());
    CHECK(mean(driving.value()) > mean(restrained.value()));
    // Inputs unchanged: no tempo, meter or kick edit.
    CHECK(in.ctx.timeMap.tempos().size() == tm.tempos().size() && in.ctx.timeMap.meters().size() == tm.meters().size());
    CHECK(kicks() == kick && g.onsets.size() == 5);
    return 0;
}

// ---------------- coordinated song route (US4) ----------------
int indexOf(const Composition& c, TrackRole r) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == r) return static_cast<int>(i);
    return -1;
}

int caseCoordinated() {
    ComposeRequest r;
    r.preset = "synthwave";
    r.seed = 3;
    r.coordinatedKickBass = true;
    ComposeReport rep;
    auto c = composeSong(r, &rep);
    CHECK(c);
    const auto& song = c.value();
    ComposeRequest d = r;
    d.coordinatedKickBass = false;
    auto def = composeSong(d);
    CHECK(def);
    CHECK(def.value().tracks.size() == song.tracks.size());
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        CHECK(song.tracks[i].name == def.value().tracks[i].name && song.tracks[i].role == def.value().tracks[i].role);
    CHECK(std::find(rep.notes.begin(), rep.notes.end(), "coordinated kick-bass route") != rep.notes.end());
    const int di = indexOf(song, TrackRole::Drums), bi = indexOf(song, TrackRole::Bass);
    CHECK(di >= 0 && bi >= 0);
    int checkedSections = 0, sharedTotal = 0;
    for (const auto& s : song.sections) {
        const Tick a = song.timeMap.barToTick(s.startBar), b = song.timeMap.barToTick(s.startBar + s.bars);
        std::set<Tick> kickOn, bassOn;
        for (const auto& n : song.tracks[static_cast<std::size_t>(di)].notes)
            if ((n.pitch == 35 || n.pitch == 36) && n.start >= a && n.start < b) kickOn.insert(n.start);
        for (const auto& n : song.tracks[static_cast<std::size_t>(bi)].notes)
            if (n.start >= a && n.start < b) bassOn.insert(n.start);
        if (kickOn.empty() || bassOn.empty()) continue;
        ++checkedSections;
        // Every on-beat (accented) final kick onset has a bass onset at the same final tick.
        const Tick beat = song.timeMap.ticksPerBeat(s.startBar);
        for (Tick t : kickOn) {
            if ((t - a) % beat != 0) continue;
            if (!bassOn.count(t)) {
                std::fprintf(stderr, "coordinated: section %s kick at %lld has no bass onset\n", s.label.c_str(), static_cast<long long>(t));
                return 1;
            }
            ++sharedTotal;
        }
        auto rel = analysis::kickBassRelationship(song, di, bi, a, b);
        for (const auto& f : rel.findings) CHECK(f.code != "rhythm.accent_displaced");
    }
    CHECK(checkedSections >= 2 && sharedTotal > 0);
    auto again = composeSong(r);
    CHECK(again && smfSha(again.value()) == smfSha(song));
    // Fallback: drums are silent in a section whose energy is below the drum role's threshold (0.4 for synthwave).
    ComposeRequest f = r;
    f.sections = {{"a", "verse", 8, 0.35}, {"b", "chorus", 8, 0.9}};
    ComposeReport frep;
    auto fs = composeSong(f, &frep);
    CHECK(fs);
    bool noted = false;
    for (const auto& n : frep.notes) noted = noted || n.rfind("section a: coordinated bass fell back to ", 0) == 0;
    CHECK(noted);
    const auto& fsong = fs.value();
    const int fdi = indexOf(fsong, TrackRole::Drums), fbi = indexOf(fsong, TrackRole::Bass);
    CHECK(fdi >= 0 && fbi >= 0);
    const Tick split = fsong.timeMap.barToTick(8);
    bool bassInA = false, drumsInA = false;
    for (const auto& n : fsong.tracks[static_cast<std::size_t>(fbi)].notes) bassInA = bassInA || n.start < split;
    for (const auto& n : fsong.tracks[static_cast<std::size_t>(fdi)].notes) drumsInA = drumsInA || n.start < split;
    CHECK(bassInA && !drumsInA);
    std::printf("coordinated: %d sections checked, %d on-beat kicks locked with the bass\n", checkedSections, sharedTotal);
    return 0;
}

// MG-1063 T018 (FR-010): the kick lock survives a non-straight groove (house swing_16th, deep_house laid_back,
// country_shuffle shuffle) and humanize: every on-beat final kick onset has a bass onset at the same final tick and no
// rhythm.accent_displaced finding is raised.
int caseCoordinatedGroove() {
    int sections = 0;
    for (const char* preset : {"house", "deep_house", "country_shuffle"}) {
        ComposeRequest r;
        r.preset = preset;
        r.seed = 5;
        r.coordinatedKickBass = true;
        auto c = composeSong(r);
        CHECK(c);
        const auto& song = c.value();
        const int di = indexOf(song, TrackRole::Drums), bi = indexOf(song, TrackRole::Bass);
        CHECK(di >= 0 && bi >= 0);
        for (const auto& s : song.sections) {
            const Tick a = song.timeMap.barToTick(s.startBar), b = song.timeMap.barToTick(s.startBar + s.bars);
            std::set<Tick> kickOn, bassOn;
            for (const auto& n : song.tracks[static_cast<std::size_t>(di)].notes)
                if ((n.pitch == 35 || n.pitch == 36) && n.start >= a && n.start < b) kickOn.insert(n.start);
            for (const auto& n : song.tracks[static_cast<std::size_t>(bi)].notes)
                if (n.start >= a && n.start < b) bassOn.insert(n.start);
            if (kickOn.empty() || bassOn.empty()) continue;
            ++sections;
            const Tick beat = song.timeMap.ticksPerBeat(s.startBar);
            for (Tick t : kickOn)
                if ((t - a) % beat == 0 && !bassOn.count(t)) {
                    std::fprintf(stderr, "coordinated_groove: %s section %s kick at %lld has no bass onset\n", preset, s.label.c_str(), static_cast<long long>(t));
                    return 1;
                }
            auto rel = analysis::kickBassRelationship(song, di, bi, a, b);
            for (const auto& f : rel.findings) CHECK(f.code != "rhythm.accent_displaced");
        }
    }
    CHECK(sections >= 6);
    std::printf("coordinated_groove: %d sections under swing_16th, laid_back and shuffle grooves keep the kick lock\n", sections);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(rhythm_guide_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "--print-baseline") return printBaseline();
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"swing", caseSwing}, {"guide", caseGuide}, {"guided", caseGuided}, {"relation", caseRelation},
                          {"energy", caseEnergy}, {"coordinated", caseCoordinated}, {"coordinated_groove", caseCoordinatedGroove}, {"parity", caseParity}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "rhythm_guide_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "rhythm_guide_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("rhythm_guide_check: OK\n");
    return 0;
}
