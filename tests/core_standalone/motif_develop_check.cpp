// Qt-free motif development check (MG-1070, the refactor plan F16-a): links only mg_core. Argument: the folder of the
// hand-written tables (tests/core_standalone/motif_develop).
// US1: real (+5) and diatonic (+3) answers of a locked 4-bar hook equal pairs_real.txt / pairs_diatonic.txt; the
// proposal keeps the hook exact; +24 outside the range -> motif.range, with the octave alternative the report states the
// shift; a key change in the source takes degrees in the key at each onset.
// US2: displacement, dotted pairing, diminution, rotation and augmentation equal their tables and keep the pitch
// sequence and span; overrun, locked, one-note, short and no-pair refusals.
// US3: the alternate ending equals endings.txt; landing 1 is hard met; a planted degree-2 ending is violated with the
// MG-1054 location text; an open ending is advisory and never violated.
#include "mg_test_main.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/generators/motif_develop.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::gen::motif;
constexpr Tick kBar = 1920;
std::string g_dir;

std::vector<std::string> tableLines(const std::string& name) {
    std::ifstream in(g_dir + "/" + name);
    std::vector<std::string> out;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        out.push_back(line);
    }
    return out;
}

std::string noteLine(const Note& n) { return std::to_string(n.start) + " " + std::to_string(n.duration) + " " + std::to_string(n.pitch); }

std::vector<std::string> pairLines(const RelationReport& r) {
    std::vector<std::string> out;
    for (const auto& p : r.pairs)
        out.push_back(std::to_string(p.sourceOnset) + " " + std::to_string(p.sourceDuration) + " " + std::to_string(p.sourcePitch) + " -> " +
                      std::to_string(p.resultOnset) + " " + std::to_string(p.resultDuration) + " " + std::to_string(p.resultPitch) +
                      (p.note.empty() ? "" : " " + p.note));
    return out;
}

Note mk(Composition& c, Tick s, Tick d, int p, bool locked = false) {
    Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = 90; n.locked = locked;
    return n;
}

Composition hookSong() {
    Composition c;
    c.sections = {{"a", "verse", 0, 12, 0.5, 0.5, false}};
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead;
    const int rows[][3] = {{0, 480, 60}, {480, 480, 62}, {960, 480, 64}, {1440, 240, 65}, {1680, 240, 66},
                           {1920, 960, 67}, {2880, 960, 64}, {3840, 1920, 62}, {5760, 960, 60}};
    for (const auto& r : rows) t.notes.push_back(mk(c, r[0], r[1], r[2], true));
    t.notes.push_back(mk(c, 8 * kBar, 480, 72));  // after the target range
    c.tracks = {t};
    return c;
}

int us1() {
    const Composition c = hookSong();
    const StableId lead = c.tracks[0].id;
    auto f = figureFromNotes(c, {lead, 0, 4 * kBar});
    CHECK(f.ok() && f.value().figure.notes.size() == 9 && f.value().figure.span == 4 * kBar);
    AnswerSpec real; real.targetBegin = 4 * kBar; real.semitones = 5; real.low = 48; real.high = 84;
    auto r = answer(c, f.value(), real);
    CHECK(r.ok() && r.value().second.holds && pairLines(r.value().second) == tableLines("pairs_real.txt"));
    // Placed through the MG-1059 proposal path: the locked hook and the note after the range stay exact.
    auto prop = placeDevelopment(c, "tok", lead, r.value().first, edit::RegenScope{{lead}, 4 * kBar, 8 * kBar});
    if (!prop) std::fprintf(stderr, "%s: %s\n", prop.error().code.c_str(), prop.error().message.c_str());
    CHECK(prop.ok());
    for (const auto& n : c.tracks[0].notes)
        CHECK(std::find(prop.value().result.tracks[0].notes.begin(), prop.value().result.tracks[0].notes.end(), n) != prop.value().result.tracks[0].notes.end());
    CHECK(prop.value().result.tracks[0].notes.size() == c.tracks[0].notes.size() + 9);
    // A development landing outside its target range is refused by the MG-1059 check.
    CHECK(CODE(placeDevelopment(c, "tok", lead, r.value().first, edit::RegenScope{{lead}, 4 * kBar, 5 * kBar}), "regen.outside_scope"));
    AnswerSpec dia = real; dia.mode = AnswerMode::Diatonic; dia.steps = 3;
    auto d = answer(c, f.value(), dia);
    CHECK(d.ok() && d.value().second.holds && pairLines(d.value().second) == tableLines("pairs_diatonic.txt"));
    // Range: +24 leaves 48..84 -> motif.range naming the first note; with the octave alternative: -1 octave, stated.
    AnswerSpec up = real; up.semitones = 24;
    auto bad = answer(c, f.value(), up);
    CHECK(CODE(bad, "motif.range") && bad.error().message.find("note 2 ") != std::string::npos);
    up.allowOctave = true;
    auto oct = answer(c, f.value(), up);
    CHECK(oct.ok() && oct.value().second.octaveShift == -1 && oct.value().second.holds);
    CHECK(oct.value().first[0].pitch == 72 && relationReportText(oct.value().second).find("octave_shift: -1") != std::string::npos);
    // Key change at bar 2 to G major: F# (66) at bar 2 is degree 7 there, so +1 step gives G (67), not a chromatic note.
    {
        Composition k = c;
        k.keyChanges.push_back(KeyChange{1, KeySignature{7, "major"}});
        auto kf = figureFromNotes(k, {lead, 0, 4 * kBar});
        CHECK(kf.ok());
        AnswerSpec one = dia; one.steps = 1;
        auto a1 = answer(k, kf.value(), one);
        CHECK(a1.ok());
        // F# (66) at 1680 is still in bar 1 (C major): chromatic, follows F: G + 1 = 68.
        CHECK(a1.value().first[4].pitch == 68 && a1.value().second.pairs[4].note == "chromatic_source");
        CHECK(a1.value().first[5].pitch == 69);  // 67 at bar 2 (G, degree 1 in G major) -> A
        CHECK(a1.value().first[6].pitch == 66 && a1.value().second.pairs[6].note.empty());  // E in G major -> F#
        auto c1 = answer(c, f.value(), one);  // without the key change: E -> F
        CHECK(c1.ok() && c1.value().first[6].pitch == 65 && a1.value().second.holds && c1.value().second.holds);
    }
    std::printf("us1: real and diatonic answers equal the tables, octave alternative -1, key change ok\n");
    return 0;
}

NoteFigure phrase(std::vector<std::array<int, 3>> rows, Tick span, bool lockFirst = false) {
    Composition c;
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead;
    for (std::size_t i = 0; i < rows.size(); ++i) t.notes.push_back(mk(c, rows[i][0], rows[i][1], rows[i][2], lockFirst && i == 0));
    c.tracks = {t};
    return figureFromNotes(c, {t.id, 0, span}).value();
}

std::vector<std::string> lines(const std::vector<Note>& ns) {
    std::vector<std::string> out;
    for (const auto& n : ns) out.push_back(noteLine(n));
    return out;
}

int us2() {
    const NoteFigure p = phrase({{0, 480, 60}, {480, 480, 62}, {960, 480, 64}, {1440, 480, 65}}, kBar);
    auto check = [&](const NoteFigure& f, RhythmRelation r, const char* table) {
        auto v = varyRhythm(f, r);
        if (!v) { std::fprintf(stderr, "%s: %s\n", v.error().code.c_str(), v.error().message.c_str()); return false; }
        Tick sum = 0;
        for (const auto& n : v.value().first) sum += n.duration;
        const bool fits = std::all_of(v.value().first.begin(), v.value().first.end(), [&](const Note& n) { return n.start + n.duration <= f.figure.span; });
        const bool ok = lines(v.value().first) == tableLines(table) && v.value().second.holds && fits && sum <= f.figure.span;
        if (!ok) std::fprintf(stderr, "%s:\n%s", table, relationReportText(v.value().second).c_str());
        return ok;
    };
    RhythmRelation disp; disp.kind = RhythmKind::Displacement; disp.offset = 720;
    CHECK(check(p, disp, "ticks_displacement.txt"));
    RhythmRelation dot; dot.kind = RhythmKind::Dotted;
    CHECK(check(p, dot, "ticks_dotted.txt"));
    RhythmRelation dim; dim.kind = RhythmKind::Diminish; dim.p = 1; dim.q = 2;
    CHECK(check(p, dim, "ticks_diminish.txt"));
    RhythmRelation rot; rot.kind = RhythmKind::Rotate; rot.k = 1;
    CHECK(check(phrase({{0, 720, 60}, {720, 240, 62}, {960, 480, 64}, {1440, 480, 65}}, kBar), rot, "ticks_rotate.txt"));
    RhythmRelation aug; aug.kind = RhythmKind::Augment; aug.p = 3; aug.q = 2;
    CHECK(check(phrase({{0, 240, 60}, {240, 240, 62}, {480, 240, 64}, {720, 240, 65}}, kBar), aug, "ticks_augment.txt"));
    // Pitch sequence kept in onset order (diminish, dotted) and rotated for displacement: checked by the tables.
    // Refusals.
    CHECK(CODE(varyRhythm(p, aug), "motif.overrun"));
    CHECK(CODE(varyRhythm(phrase({{0, 480, 60}}, kBar), dot), "motif.invalid"));
    CHECK(CODE(varyRhythm(phrase({{0, 480, 60}, {480, 480, 62}, {960, 480, 64}, {1440, 480, 65}}, kBar, true), disp), "motif.locked"));
    RhythmRelation tiny; tiny.kind = RhythmKind::Diminish; tiny.p = 1; tiny.q = 8;
    CHECK(CODE(varyRhythm(phrase({{0, 120, 60}, {120, 120, 62}}, kBar), tiny), "motif.invalid"));
    CHECK(CODE(varyRhythm(phrase({{0, 20, 60}, {120, 120, 62}}, kBar), dim), "motif.invalid"));
    CHECK(CODE(varyRhythm(phrase({{0, 720, 60}, {720, 480, 62}, {1200, 720, 64}}, kBar), dot), "motif.invalid"));
    std::printf("us2: five relations equal their tables; overrun, one-note, locked, short and no-pair refused\n");
    return 0;
}

int us3() {
    Composition c;
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead;
    const int rows[][3] = {{0, 480, 64}, {480, 480, 65}, {960, 960, 67}, {1920, 480, 65}, {2400, 480, 64}, {2880, 480, 62}, {3360, 480, 65}};
    for (Tick base : {Tick{0}, 2 * kBar})
        for (const auto& r : rows) t.notes.push_back(mk(c, base + r[0], r[1], r[2]));
    c.tracks = {t};
    auto f = figureFromNotes(c, {t.id, 2 * kBar, 4 * kBar});
    CHECK(f.ok());
    const auto table = tableLines("endings.txt");
    const std::vector<std::string> wantLand(table.begin() + 1, table.begin() + 3), wantOpen(table.begin() + 4, table.begin() + 6);
    EndingSpec land; land.landing = 1;
    auto e = alternateEnding(c, f.value(), land);
    CHECK(e.ok() && lines(e.value().first) == wantLand);
    const auto& fd = *e.value().second.landing;
    CHECK(fd.code == "motif.landing" && fd.severity == analysis::FindingSeverity::Hard && fd.status == analysis::FindingStatus::Met);
    CHECK(fd.actual == "degree 1" && analysis::locationText(fd.location) == "T0:4.4.0 [7200,7680)");
    // Placed: every note before the final two beats is unchanged.
    auto prop = placeDevelopment(c, "tok", t.id, e.value().first, edit::RegenScope{{t.id}, 2 * kBar + 2880, 4 * kBar});
    CHECK(prop.ok());
    for (const auto& n : c.tracks[0].notes)
        if (n.start < 2 * kBar + 2880)
            CHECK(std::find(prop.value().result.tracks[0].notes.begin(), prop.value().result.tracks[0].notes.end(), n) != prop.value().result.tracks[0].notes.end());
    // Planted wrong ending: the last note on D (degree 2).
    Note wrong = e.value().first.back();
    wrong.pitch = 62;
    wrong.id = 4242;
    auto v = landingFinding(c, t.id, wrong, land);
    CHECK(v.status == analysis::FindingStatus::Violated && v.severity == analysis::FindingSeverity::Hard && v.actual == "degree 2");
    CHECK(v.message.find("T0:4.4.0 [7200,7680)") != std::string::npos);
    // Open ending: advisory, never violated.
    EndingSpec open;
    auto o = alternateEnding(c, f.value(), open);
    CHECK(o.ok() && lines(o.value().first) == wantOpen);
    CHECK(o.value().second.landing->severity == analysis::FindingSeverity::Advisory &&
          o.value().second.landing->status != analysis::FindingStatus::Violated);
    CHECK(landingFinding(c, t.id, wrong, open).status != analysis::FindingStatus::Violated);
    std::printf("us3: ending equals the table, landing met at %s, planted degree 2 violated, open advisory\n",
                analysis::locationText(fd.location).c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(motif_develop_core_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: motif_develop_core_check <table folder>\n"); return 2; }
    g_dir = argv[1];
    if (tableLines("pairs_real.txt").empty()) { std::fprintf(stderr, "tables not found in %s\n", g_dir.c_str()); return 2; }
    if (int rc = us1()) return rc;
    if (int rc = us2()) return rc;
    if (int rc = us3()) return rc;
    std::printf("motif_develop_check: OK\n");
    return 0;
}
