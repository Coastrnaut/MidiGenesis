// MG-1270 theme check: a three-section song states a five-note theme in every section; re-pitching one section while its
// tags stay lowers the realised recurrence and flags that section, while the tag count (the planted failure) does not
// move. Also the limits: whole shifts, partly changed sections, cut statements, key changes, doubled onsets, missing
// evidence, and a compiled plan. Qt-free (mg_core only), offline. Prints "theme_check_check: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/theme_check.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;
constexpr Tick BAR = 1920;
const std::vector<int> kTheme = {60, 64, 62, 67, 65};  // C major steps 0 2 1 4 3

bool near(double a, double b) { return std::fabs(a - b) <= 1e-12; }

Note themeNote(Composition& c, Tick start, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = Q;
    n.pitch = pitch;
    n.velocity = 90;
    n.motifId = "HOOK";
    return n;
}
// Three sections of four bars; each states the theme twice, at its bars 1 and 3.
Composition song() {
    Composition c;
    c.key = {0, "major"};
    c.motifs.push_back({"HOOK", {0, 2, 1, 4, 3}, std::vector<Tick>(5, Q), "test"});
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int s = 0; s < 3; ++s) {
        Section section;
        section.label = std::string(1, static_cast<char>('A' + s));
        section.startBar = s * 4;
        section.bars = 4;
        c.sections.push_back(section);
        for (int statement = 0; statement < 2; ++statement)
            for (std::size_t i = 0; i < kTheme.size(); ++i)
                lead.notes.push_back(themeNote(c, (s * 4 + statement * 2) * BAR + static_cast<Tick>(i) * Q, kTheme[i]));
    }
    c.tracks.push_back(lead);
    return c;
}
// The ten notes of section B are notes 10 to 19.
void repitch(Composition& c, std::size_t from, std::size_t to) {
    const int wrong[] = {60, 60, 69, 59, 72};
    for (std::size_t i = from; i < to; ++i) c.tracks[0].notes[i].pitch = wrong[i % 5];
}
double tagMetric(const Composition& c) {
    for (const auto& m : computeMetrics(c))
        if (m.id == "longform.theme_recurrence" && !m.unknown) return m.value;
    return -1.0;
}

int repitchedSection() {
    const auto whole = themeCheck(song());
    CHECK(whole.checked && whole.mainTheme == "HOOK" && whole.themes.size() == 1);
    CHECK(near(*whole.taggedRecurrence, 1.0) && near(*whole.realisedRecurrence, 1.0) && whole.findings.empty());
    CHECK(whole.themes[0].sections.size() == 3 && whole.themes[0].sections[1].statements == 2 && whole.themes[0].sections[1].realisedNotes == 10);

    Composition changed = song();
    repitch(changed, 10, 20);
    const auto r = themeCheck(changed);
    CHECK(near(*r.realisedRecurrence, 2.0 / 3.0));
    CHECK(r.findings.size() == 1 && r.findings[0].code == "theme.not_realised" && r.findings[0].severity == FindingSeverity::Advisory);
    CHECK(r.findings[0].extra["section_index"].asInt() == 1 && r.findings[0].extra["theme"].asString() == "HOOK");
    CHECK(r.findings[0].location.startTick == 4 * BAR && r.findings[0].location.endTick == 8 * BAR && r.findings[0].location.noteIds.size() == 10);
    CHECK(!r.themes[0].sections[1].realises && r.themes[0].sections[0].realises && r.themes[0].sections[2].realises);
    // Planted failure: the count of tagged sections does not move, here and in the registered metric.
    CHECK(near(*r.taggedRecurrence, 1.0) && near(tagMetric(changed), 1.0) && near(tagMetric(song()), 1.0));
    CHECK(themeCheckJson(r).dump() == themeCheckJson(themeCheck(changed)).dump());
    return 0;
}

int limits() {
    // The whole section two scale steps up keeps its intervals (C major: C E D G F -> E G F B A).
    Composition moved = song();
    const int up[] = {64, 67, 65, 71, 69};
    for (std::size_t i = 10; i < 20; ++i) moved.tracks[0].notes[i].pitch = up[i % 5];
    CHECK(near(*themeCheck(moved).realisedRecurrence, 1.0));
    // One of two statements off: half of the notes, not flagged.
    Composition half = song();
    repitch(half, 15, 20);
    auto r = themeCheck(half);
    CHECK(near(r.themes[0].sections[1].share, 0.5) && r.themes[0].sections[1].realises && r.findings.empty());
    // A statement cut by the section end counts from three notes on.
    Composition cut = song();
    auto& notes = cut.tracks[0].notes;
    notes.erase(notes.begin() + 18, notes.begin() + 20);
    r = themeCheck(cut);
    CHECK(r.themes[0].sections[1].taggedNotes == 8 && r.themes[0].sections[1].realisedNotes == 8 && r.themes[0].sections[1].statements == 2);
    notes.erase(notes.begin() + 17);
    r = themeCheck(cut);
    CHECK(r.themes[0].sections[1].taggedNotes == 7 && r.themes[0].sections[1].realisedNotes == 5);
    // A section in another key is also read in that key: the theme in D flat major.
    Composition flat = song();
    for (std::size_t i = 10; i < 20; ++i) flat.tracks[0].notes[i].pitch += 1;
    flat.keyChanges.push_back({4, {1, "major"}});
    flat.keyChanges.push_back({8, {0, "major"}});
    CHECK(near(*themeCheck(flat).realisedRecurrence, 1.0));
    // Octave doubling below the line: the highest tagged note per onset is compared.
    Composition doubled = song();
    for (std::size_t i = 0; i < 30; ++i) {
        Note low = doubled.tracks[0].notes[i];
        low.id = doubled.allocateId();
        low.pitch -= 12;
        doubled.tracks[0].notes.push_back(low);
    }
    r = themeCheck(doubled);
    CHECK(r.themes[0].sections[0].taggedNotes == 10 && near(*r.realisedRecurrence, 1.0));
    // Rhythm is not compared.
    Composition slow = song();
    slow.tracks[0].notes[4].start += Q / 2;
    CHECK(near(*themeCheck(slow).realisedRecurrence, 1.0));
    return 0;
}

int nothingToCheck() {
    auto refused = [](const Composition& c) {
        const auto r = themeCheck(c);
        const Json j = themeCheckJson(r);
        return !r.checked && !r.reason.empty() && !r.taggedRecurrence && !r.realisedRecurrence && j["realised_recurrence"].isNull() && r.findings.empty();
    };
    Composition noTheme = song();
    noTheme.motifs.clear();
    CHECK(refused(noTheme));
    Composition noSection = song();
    noSection.sections.clear();
    CHECK(refused(noSection));
    Composition noTag = song();
    for (auto& n : noTag.tracks[0].notes) n.motifId.clear();
    CHECK(refused(noTag));
    // One note has no interval: listed, not checkable, nothing flagged.
    Composition one = song();
    one.motifs[0].degrees = {0};
    const auto r = themeCheck(one);
    CHECK(r.checked && r.themes.size() == 1 && !r.themes[0].checkable && !r.themes[0].reason.empty());
    CHECK(near(*r.taggedRecurrence, 1.0) && !r.realisedRecurrence && r.findings.empty());
    return 0;
}

// The check reads themes as the plan compiler writes them.
int compiledPlan() {
    const char* plan =
        "MGL 1\nCOMPOSITION \"Theme\"\nKEY D_MINOR\nTEMPO 120\nMETER 4/4\nSECTION ONE 4 BARS { TYPE VERSE }\nSECTION TWO 4 BARS { TYPE CHORUS }\n"
        "THEME HOOK { MOTIF D5 F5 E5 A5 G5 F5; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 }\n"
        "TRACK LEAD { ROLE LEAD; REGISTER A3..C6; THEME HOOK }\n";
    auto parsed = mgl::parseText(plan);
    CHECK(parsed.ok());
    auto compiled = mgl::compile(*parsed.document);
    CHECK(compiled.ok());
    Composition c = *compiled.composition;
    auto r = themeCheck(c);
    CHECK(r.checked && r.mainTheme == "HOOK" && r.realisedRecurrence && near(*r.realisedRecurrence, 1.0));
    CHECK(near(*r.taggedRecurrence, tagMetric(c)));
    const Tick second = c.timeMap.barToTick(4);
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.start >= second && !n.motifId.empty()) n.pitch = 62;
    r = themeCheck(c);
    CHECK(near(*r.realisedRecurrence, 0.5) && r.findings.size() == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(theme_check_check) {
    if (repitchedSection() || limits() || nothingToCheck() || compiledPlan()) return 1;
    std::printf("theme_check_check: OK\n");
    return 0;
}
