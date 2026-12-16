// MG-1066 (the refactor plan F17-a) song from an 8-bar source: a hand source (locked Lead hook, Chords track, 4 two-bar chords,
// 4/4 at 480 PPQ: bar = 1920 ticks) extended to 64 bars; checks use an independent tick table (bar x 1920), planted
// faults for every diagnosis code, transitions and the three-arm comparison. Qt-free, offline.
// Usage: song_from_source_check [arrangement|dropout|transitions|baseline]
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::arrange;
using T = TrackRole;

constexpr Tick kBar = 1920;  // independent tick table: 4/4 at 480 PPQ

std::string smfSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

Composition source() {
    Composition c;
    c.timeMap.setTempo(0, 100.0);
    Section s;
    s.label = "loop";
    s.startBar = 0;
    s.bars = 8;
    c.sections = {s};
    const int roots[] = {9, 5, 0, 7};  // Am F C G, two bars each
    const char* names[] = {"Am", "F", "C", "G"};
    for (int i = 0; i < 4; ++i) {
        ChordEvent e;
        e.start = i * 2 * kBar;
        e.duration = 2 * kBar;
        e.symbol = names[i];
        e.root = roots[i];
        e.pitchClasses = i == 0 ? std::vector<int>{9, 0, 4} : i == 1 ? std::vector<int>{5, 9, 0} : i == 2 ? std::vector<int>{0, 4, 7} : std::vector<int>{7, 11, 2};
        c.chords.push_back(e);
    }
    Track hook;
    hook.name = "Hook";
    hook.role = T::Lead;
    hook.channel = 0;
    hook.program = 81;
    hook.locked = true;
    const int line[] = {69, 72, 76, 74, 72, 69, 67, 69};
    for (int b = 0; b < 8; ++b)
        for (int q = 0; q < 2; ++q) {
            Note n{0, b * kBar + q * 960, 720, line[(b + q) % 8], 96};
            n.locked = true;
            hook.notes.push_back(n);
        }
    Track keys;
    keys.name = "Keys";
    keys.role = T::Chords;
    keys.channel = 1;
    keys.program = 4;
    for (int b = 0; b < 8; ++b)
        for (int pc : c.chords[static_cast<std::size_t>(b / 2)].pitchClasses) keys.notes.push_back(Note{0, b * kBar, kBar - 60, 60 + pc, 70});
    c.tracks = {hook, keys};
    return c;
}

SongFromSourceRequest brief(bool transitions) {
    SongFromSourceRequest r;
    r.source = source();
    r.preset = "synthwave";
    r.seed = 1;
    r.requestedBars = 64;
    r.sections = {
        {"intro", "intro", 8, 0.3, {T::Lead, T::Chords, T::Pad}, true, "none"},
        {"build", "build", 8, 0.55, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass}, true, "none"},
        {"chorus", "chorus", 16, 0.9, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass, T::Arpeggio}, true, transitions ? "fill" : "none"},
        {"break", "breakdown", 8, 0.4, {T::Chords, T::Pad, T::Bass}, true, "none"},
        {"final", "chorus", 24, 0.95, {T::Lead, T::Chords, T::Pad, T::Drums, T::Bass, T::Arpeggio}, true, transitions ? "pickup" : "none"},
    };
    return r;
}

int trackIndex(const Composition& c, const std::string& name) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].name == name) return static_cast<int>(i);
    return -1;
}
int roleIndex(const Composition& c, TrackRole r) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == r) return static_cast<int>(i);
    return -1;
}
bool hasCode(const std::vector<analysis::Finding>& v, const std::string& code) {
    return std::any_of(v.begin(), v.end(), [&](const analysis::Finding& f) { return f.code == code; });
}
void dump(const std::vector<analysis::Finding>& v) {
    for (const auto& f : v) std::fprintf(stderr, "finding %s: %s (%s)\n", f.code.c_str(), f.message.c_str(), analysis::locationText(f.location).c_str());
}
std::string code(const Result<Composition>& r) { return r ? std::string("ok") : r.error().code; }

int caseArrangement() {
    const auto req = brief(false);
    SongFromSourceReport rep;
    auto r = songFromSource(req, &rep);
    if (!r) std::fprintf(stderr, "%s\n", r.error().message.c_str());
    CHECK(r);
    const Composition& song = r.value();
    CHECK(song.totalBars() == 64 && song.sections.size() == 5);
    const int starts[] = {0, 8, 16, 32, 40};
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(song.sections[i].label == req.sections[i].label && song.sections[i].bars == req.sections[i].bars && song.sections[i].startBar == starts[i]);
        CHECK(song.timeMap.barToTick(song.sections[i].startBar) == starts[i] * kBar);
        CHECK(song.sections[i].energy == req.sections[i].energy);
    }
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) CHECK(n.end() <= 64 * kBar);
    // Chords: the 4 source chords every 8 bars (32 in 64 bars) at independently computed ticks.
    CHECK(song.chords.size() == 32);
    for (std::size_t i = 0; i < song.chords.size(); ++i) {
        CHECK(song.chords[i].start == static_cast<Tick>(i) * 2 * kBar && song.chords[i].duration == 2 * kBar);
        CHECK(song.chords[i].symbol == req.source.chords[i % 4].symbol);
    }
    // Protected hook: exact copies (locked) in every carrying section that lists Lead.
    const int hi = trackIndex(song, "Hook");
    CHECK(hi >= 0 && song.tracks[static_cast<std::size_t>(hi)].locked);
    std::multiset<std::tuple<Tick, Tick, int, int>> got, want;
    for (const auto& n : song.tracks[static_cast<std::size_t>(hi)].notes) {
        CHECK(n.locked);
        got.insert({n.start, n.duration, n.pitch, n.velocity});
    }
    for (std::size_t i = 0; i < 5; ++i) {
        if (std::find(req.sections[i].roles.begin(), req.sections[i].roles.end(), T::Lead) == req.sections[i].roles.end()) continue;
        for (int k = 0; k * 8 < req.sections[i].bars; ++k)
            for (const auto& n : req.source.tracks[0].notes) {
                const Tick s = (starts[i] + k * 8) * kBar + n.start;
                if (s < (starts[i] + req.sections[i].bars) * kBar) want.insert({s, n.duration, n.pitch, n.velocity});
            }
    }
    CHECK(got == want);
    CHECK(got.size() == 16 * 7);  // 7 cycles of 8 bars carry the hook (break excluded)
    // Diagnosis: clean.
    auto clean = diagnoseArrangement(song, req);
    dump(clean);
    CHECK(clean.empty());
    // Determinism (FR-010).
    auto again = songFromSource(req);
    CHECK(again && smfSha(again.value()) == smfSha(song));
    // Truncated: the final section cut by 8 bars.
    Composition cut = song;
    cut.sections.back().bars -= 8;
    for (auto& t : cut.tracks)
        t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.start >= 56 * kBar; }), t.notes.end());
    CHECK(cut.totalBars() == 56 && hasCode(diagnoseArrangement(cut, req), "arrangement.truncated"));
    // Repeat-only arm.
    CHECK(hasCode(diagnoseArrangement(repeatOnly(req.source, req.sections), req), "arrangement.repeat_only"));
    // Protected change: one hook note in the chorus moved a semitone.
    Composition moved = song;
    for (auto& n : moved.tracks[static_cast<std::size_t>(hi)].notes)
        if (n.start == 16 * kBar) { n.pitch += 1; break; }
    CHECK(hasCode(diagnoseArrangement(moved, req), "arrangement.protected_changed"));
    // Refusals.
    auto bad = req;
    bad.source.sections[0].bars = 7;
    for (auto& t : bad.source.tracks)
        t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.end() > 7 * kBar; }), t.notes.end());
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_source");
    bad = req;
    bad.source.tracks[1].notes.push_back(Note{0, 8 * kBar - 100, 400, 60, 70});
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_source");
    bad = req;
    bad.source.chords.clear();
    CHECK(code(songFromSource(bad)) == "song_from_source.no_harmony");
    bad = req;
    bad.requestedBars = 72;
    CHECK(code(songFromSource(bad)) == "song_from_source.bar_mismatch");
    bad = req;
    bad.sections.clear();
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_sections");
    bad = req;
    bad.sections[1].bars = 0;
    bad.requestedBars = 56;
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_sections");
    bad = req;
    bad.sections[2].transitionIn = "riser";
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_sections");
    bad = req;
    bad.sections[0].transitionIn = "fill";
    CHECK(code(songFromSource(bad)) == "song_from_source.bad_sections");
    // MG-1066 T016: 15 melodic source tracks fill every melodic channel; a generated role has none left.
    bad = req;
    for (int ch = 0, k = 0; ch < 16; ++ch) {
        if (ch == kPercussionChannel || ch == 0 || ch == 1) continue;
        Track x;
        x.name = "Extra" + std::to_string(k++);
        x.role = T::Other;
        x.channel = ch;
        bad.source.tracks.push_back(x);
    }
    CHECK(code(songFromSource(bad)) == "score.channels_exhausted");
    // MG-1066 T017: partial cycles: a 12-bar section holds 1.5 source cycles, a following 4-bar one the first 4 bars.
    auto part = req;
    part.requestedBars = 16;
    part.sections = {{"a", "verse", 12, 0.5, {T::Lead, T::Chords}, true, "none"}, {"b", "verse", 4, 0.5, {T::Lead, T::Chords}, true, "none"}};
    auto pr = songFromSource(part);
    CHECK(pr);
    std::multiset<Tick> pgot, pwant;
    for (const auto& n : pr.value().tracks[static_cast<std::size_t>(trackIndex(pr.value(), "Hook"))].notes) pgot.insert(n.start);
    for (const auto& n : req.source.tracks[0].notes) {
        pwant.insert(n.start);                                       // a, cycle 1 (bars 0-7)
        if (n.start < 4 * kBar) pwant.insert(8 * kBar + n.start);    // a, half cycle (bars 8-11)
        if (n.start < 4 * kBar) pwant.insert(12 * kBar + n.start);   // b, first 4 bars (bars 12-15)
    }
    CHECK(pgot == pwant);
    // Only source roles are listed, so the song is the plain repetition: repeat_only is the one expected finding.
    const auto pf = diagnoseArrangement(pr.value(), part);
    dump(pf);
    CHECK(pf.size() == 1 && pf[0].code == "arrangement.repeat_only");
    std::printf("arrangement: 64 bars, 5 sections, 32 chords, %zu protected hook notes exact; truncated, repeat_only, protected_changed and refusals checked\n",
                got.size());
    return 0;
}

int caseDropout() {
    const auto req = brief(false);
    auto r = songFromSource(req);
    CHECK(r);
    const Composition& song = r.value();
    const int di = roleIndex(song, T::Drums);
    CHECK(di >= 0);
    auto drumsIn = [&](const Composition& c, Tick a, Tick b) {
        int k = 0;
        for (const auto& n : c.tracks[static_cast<std::size_t>(di)].notes) k += n.start >= a && n.start < b;
        return k;
    };
    CHECK(drumsIn(song, 0, 8 * kBar) == 0);              // intro: not listed
    CHECK(drumsIn(song, 8 * kBar, 16 * kBar) > 0);       // build
    CHECK(drumsIn(song, 16 * kBar, 32 * kBar) > 0);      // chorus
    CHECK(drumsIn(song, 32 * kBar, 40 * kBar) == 0);     // break: dropped out
    CHECK(drumsIn(song, 40 * kBar, 41 * kBar) > 0);      // re-entry in the first bar of the final
    Composition missing = song;
    auto& mn = missing.tracks[static_cast<std::size_t>(di)].notes;
    mn.erase(std::remove_if(mn.begin(), mn.end(), [](const Note& n) { return n.start >= 16 * kBar && n.start < 32 * kBar; }), mn.end());
    auto f1 = diagnoseArrangement(missing, req);
    CHECK(std::any_of(f1.begin(), f1.end(), [](const analysis::Finding& f) {
        return f.code == "arrangement.role_missing" && f.requested == roleName(T::Drums) + " in chorus";
    }));
    Composition planted = song;
    planted.tracks[static_cast<std::size_t>(di)].notes.push_back(Note{planted.allocateId(), 34 * kBar, 60, 36, 100});
    CHECK(hasCode(diagnoseArrangement(planted, req), "arrangement.role_unexpected"));
    std::printf("dropout: drums silent in intro and break, present in build/chorus/final with re-entry at bar 41; role faults reported\n");
    return 0;
}

int caseTransitions() {
    const auto plain = brief(false), withT = brief(true);
    SongFromSourceReport rep;
    auto a = songFromSource(plain);
    auto b = songFromSource(withT, &rep);
    CHECK(a && b);
    const Tick fill0 = 16 * kBar - 4 * 480, fill1 = 16 * kBar, pick0 = 40 * kBar - 4 * 480, pick1 = 40 * kBar;
    auto inWin = [&](Tick t) { return (t >= fill0 && t < fill1) || (t >= pick0 && t < pick1); };
    // Event diff: per track, outside the two windows the notes are identical; chords identical.
    CHECK(a.value().chords == b.value().chords);
    for (const auto& tb : b.value().tracks) {
        const int ia = trackIndex(a.value(), tb.name);
        std::multiset<std::tuple<Tick, Tick, int, int>> xa, xb;
        if (ia >= 0)
            for (const auto& n : a.value().tracks[static_cast<std::size_t>(ia)].notes)
                if (!inWin(n.start)) xa.insert({n.start, n.duration, n.pitch, n.velocity});
        for (const auto& n : tb.notes) {
            if (!inWin(n.start)) xb.insert({n.start, n.duration, n.pitch, n.velocity});
            if (tb.name == kTransitionsTrack) CHECK(n.start >= pick0 && n.end() <= pick1);
        }
        CHECK(xa == xb);
    }
    const int ti = trackIndex(b.value(), kTransitionsTrack);
    CHECK(ti >= 0 && !b.value().tracks[static_cast<std::size_t>(ti)].notes.empty());
    const int di = roleIndex(b.value(), T::Drums);
    int fillNotes = 0;
    for (const auto& n : b.value().tracks[static_cast<std::size_t>(di)].notes) fillNotes += n.start >= fill0 && n.start < fill1 && n.pitch != 36 && n.pitch != 42;
    CHECK(fillNotes > 0);
    auto clean = diagnoseArrangement(b.value(), withT);
    dump(clean);
    CHECK(clean.empty());
    // Planted out-of-window Transitions note.
    Composition planted = b.value();
    planted.tracks[static_cast<std::size_t>(ti)].notes.push_back(Note{planted.allocateId(), 20 * kBar, 120, 72, 80});
    CHECK(hasCode(diagnoseArrangement(planted, withT), "arrangement.transition_scope"));
    // A fill into a section after a drum-less section is skipped and reported.
    auto skip = brief(false);
    skip.sections[4].transitionIn = "fill";
    SongFromSourceReport srep;
    auto s = songFromSource(skip, &srep);
    CHECK(s);
    CHECK(std::any_of(srep.notes.begin(), srep.notes.end(), [](const std::string& n) { return n.find("section final: fill skipped") == 0; }));
    std::printf("transitions: changes only inside the two 4-beat windows; fill in Drums (%d notes), pickup in Transitions; scope fault reported\n", fillNotes);
    return 0;
}

int caseBaseline() {
    const auto req = brief(true);
    auto c1 = compareArms(req);
    auto c2 = compareArms(req);
    CHECK(c1 && c2);
    CHECK(c1.value().arms.size() == 3);
    const char* names[] = {"repeat_only", "existing", "proposed"};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& a = c1.value().arms[i];
        CHECK(a.arm == names[i] && a.sha.size() == 64 && a.bars == 64 && a.rolesPerSection.size() == 5);
        CHECK(a.sha == c2.value().arms[i].sha && a.findings == c2.value().arms[i].findings);
        std::printf("arm %s: sha %s, %d findings\n", a.arm.c_str(), a.sha.c_str(), a.findings);
    }
    CHECK(c1.value().arms[0].findings >= 1);  // repeat_only diagnosed
    CHECK(c1.value().arms[2].findings == 0);
    CHECK(c1.value().uncertainty.find("no arm is preferred") != std::string::npos);
    std::printf("baseline: 3 arms, no winner, repeat run byte-identical\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_from_source_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"arrangement", caseArrangement}, {"dropout", caseDropout}, {"transitions", caseTransitions}, {"baseline", caseBaseline}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "song_from_source_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "song_from_source_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("song_from_source_check: OK\n");
    return 0;
}
