// MG-1585 backlog.cap_0211.ac02_template_keeps_tempo_ramp: applying an arrangement template (MG-442) that places an
// outro keeps the outro's ritardando on the placed outro and leaves the original song's tempo map untouched. A repeated
// short source carries its tempo points in every repeat (none past the section's end); a single-tempo song keeps one
// tempo point. Qt-free, offline, deterministic.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/templates.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;  // 4/4 at 480 ppq
constexpr Tick Q = 480;

// BPM to microseconds per quarter rounds (90 BPM -> 666667), so tempos compare within a small tolerance.
bool bpmIs(double got, double want) { return got > want - 0.01 && got < want + 0.01; }

Section sec(const char* label, const char* type, int start, int bars, double energy) {
    Section s;
    s.label = label;
    s.type = type;
    s.startBar = start;
    s.bars = bars;
    s.energy = energy;
    return s;
}

gen::TemplateSection tsec(const char* label, const char* type, int bars, double energy) {
    gen::TemplateSection s;
    s.label = label;
    s.type = type;
    s.bars = bars;
    s.energy = energy;
    return s;
}

// intro bars 0-3, verse 4-7, outro 8-11; 100 BPM, the outro slowing to 90, 80, 70 on beats 2-4 of its last bar.
Composition song(bool ramp) {
    Composition c;
    c.title = "tempo fixture";
    c.timeMap.setTempo(0, 100.0);
    c.sections = {sec("intro", "intro", 0, 4, 0.3), sec("verse", "verse", 4, 4, 0.5), sec("outro", "outro", 8, 4, 0.3)};
    Track tr;
    tr.id = c.allocateId();
    tr.name = "keys";
    tr.role = TrackRole::Piano;
    tr.channel = 0;
    for (int bar = 0; bar < 12; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * B;
        n.duration = Q;
        n.pitch = 60 + bar;
        tr.notes.push_back(n);
    }
    c.tracks.push_back(tr);
    if (ramp) {
        c.timeMap.setTempo(11 * B + Q, 90.0);
        c.timeMap.setTempo(11 * B + 2 * Q, 80.0);
        c.timeMap.setTempo(11 * B + 3 * Q, 70.0);
    }
    return c;
}

gen::ArrangementTemplate form(std::vector<gen::TemplateSection> sections) {
    gen::ArrangementTemplate t;
    t.id = "tempo_form";
    t.name = "Tempo form";
    t.family = "test";
    t.description = "test-only form";
    t.sources = "test";
    t.historical = true;  // test-only: no declared window
    t.sections = std::move(sections);
    return t;
}

bool sameTempos(const TimeMap& a, const TimeMap& b) {
    if (a.tempos().size() != b.tempos().size()) return false;
    for (std::size_t i = 0; i < a.tempos().size(); ++i)
        if (a.tempos()[i].tick != b.tempos()[i].tick || a.tempos()[i].microsPerQuarter != b.tempos()[i].microsPerQuarter) return false;
    return true;
}

// MG-3919 (CAP-0501 AC-5): intro bars 0-3, verse 4-7, bridge 8-11 at 100 BPM; the bridge drops to 84 BPM on beat 3 of its
// first bar and comes back to 100 BPM on beat 1 of its last bar.
Composition bridgeSong(bool changes) {
    Composition c = song(false);
    c.title = "bridge tempo fixture";
    c.sections = {sec("intro", "intro", 0, 4, 0.3), sec("verse", "verse", 4, 4, 0.5), sec("bridge", "bridge", 8, 4, 0.6)};
    if (changes) {
        c.timeMap.setTempo(8 * B + 2 * Q, 84.0);
        c.timeMap.setTempo(11 * B, 100.0);
    }
    return c;
}

struct Expected { Tick tick; double bpm; };

// Empty when every expected change holds from its tick on and the tempo just before it is different; else the first miss.
std::string tempoMiss(const TimeMap& tm, const std::vector<Expected>& want) {
    for (std::size_t i = 0; i < want.size(); ++i) {
        const Expected& e = want[i];
        if (!bpmIs(tm.bpmAt(e.tick), e.bpm)) return "tick " + std::to_string(e.tick) + ": " + std::to_string(tm.bpmAt(e.tick)) + " BPM, not " + std::to_string(e.bpm);
        if (i > 0 && bpmIs(tm.bpmAt(e.tick - 1), e.bpm)) return "the change at tick " + std::to_string(e.tick) + " starts earlier";
        const Tick next = i + 1 < want.size() ? want[i + 1].tick : e.tick + 1;
        if (!bpmIs(tm.bpmAt(next - 1), e.bpm)) return "tick " + std::to_string(next - 1) + ": the tempo changes before tick " + std::to_string(next);
    }
    return {};
}

int bridgeCase() {
    const Composition s = bridgeSong(true);
    const TimeMap before = s.timeMap;
    auto r = adaptToTemplate(s, form({tsec("intro", "intro", 4, 0.3), tsec("verse", "verse", 4, 0.5), tsec("verse2", "verse", 4, 0.5),
                                      tsec("bridge", "bridge", 4, 0.6), tsec("verse3", "verse", 4, 0.5)}));
    CHECK(r.ok());
    const auto& a = r.value();
    CHECK(a.sections.size() == 5 && a.sections[3].sourceLabel == "bridge");
    const TimeMap& tm = a.result.timeMap;
    // The placed bridge starts at bar 12 (0-based): 84 BPM from its beat 3, 100 BPM again from its last bar (15); the closing
    // verse (bars 16-19) at 100 BPM.
    const std::vector<Expected> want = {{0, 100.0}, {12 * B + 2 * Q, 84.0}, {15 * B, 100.0}};
    if (const auto miss = tempoMiss(tm, want); !miss.empty()) {
        std::fprintf(stderr, "bridge tempo: %s\n", miss.c_str());
        return 1;
    }
    CHECK(bpmIs(tm.bpmAt(16 * B), 100.0) && bpmIs(tm.bpmAt(20 * B - 1), 100.0));
    CHECK(sameTempos(s.timeMap, before));  // the source map is unchanged
    // Planted fault absolute-tick: the bridge's changes kept at their source ticks.
    TimeMap planted;
    planted.setTempo(0, 100.0);
    planted.setTempo(8 * B + 2 * Q, 84.0);
    planted.setTempo(11 * B, 100.0);
    CHECK(!tempoMiss(planted, want).empty());
    // MG-2118: a placed section that is too short for a tempo change says so. The bridge of 2 bars takes the change of its first
    // bar and leaves out the one in its last (bar 12 of the song); a bridge of 1 bar at the end of a longer ramp names every bar once.
    const auto left = [](const TemplateAdaptation& x) {
        std::vector<std::string> found;
        for (const auto& n : x.notices)
            if (n.find("left out") != std::string::npos) found.push_back(n);
        return found;
    };
    CHECK(left(a).empty());
    auto brief = adaptToTemplate(s, form({tsec("verse", "verse", 4, 0.5), tsec("bridge", "bridge", 2, 0.6), tsec("verse2", "verse", 4, 0.5)}));
    CHECK(brief.ok());
    CHECK(left(brief.value()) == std::vector<std::string>{"1 tempo change(s) left out of 'bridge', in bar(s) 12 of the song: only 2 of the 4 bars were placed"});
    Composition many = s;
    many.timeMap.setTempo(10 * B, 90.0);
    many.timeMap.setTempo(10 * B + Q, 95.0);
    auto shortest = adaptToTemplate(many, form({tsec("bridge", "bridge", 1, 0.6)}));
    CHECK(shortest.ok());
    CHECK(left(shortest.value()) == std::vector<std::string>{"3 tempo change(s) left out of 'bridge', in bar(s) 11, 12 of the song: only 1 of the 4 bars were placed"});
    // The notice is all that is new: the music is what it was.
    CHECK(brief.value().result.timeMap.tempos().size() == 3 && brief.value().notesPlaced == 10);
    // A song without tempo changes keeps one tempo point.
    auto flat = adaptToTemplate(bridgeSong(false), form({tsec("intro", "intro", 4, 0.3), tsec("verse", "verse", 4, 0.5), tsec("verse2", "verse", 4, 0.5),
                                                         tsec("bridge", "bridge", 4, 0.6), tsec("verse3", "verse", 4, 0.5)}));
    CHECK(flat.ok() && flat.value().result.timeMap.tempos().size() == 1);
    // A placed bridge of 2 bars ends before the change in the source bridge's last bar: 84 BPM still starts at its beat 3, the
    // later change isn't placed in the section after it, and that section starts at its own 100 BPM.
    auto cut = adaptToTemplate(s, form({tsec("verse", "verse", 4, 0.5), tsec("bridge", "bridge", 2, 0.6), tsec("verse2", "verse", 4, 0.5)}));
    CHECK(cut.ok() && cut.value().sections.size() == 3 && cut.value().sections[1].sourceLabel == "bridge");
    if (const auto miss = tempoMiss(cut.value().result.timeMap, {{0, 100.0}, {4 * B + 2 * Q, 84.0}, {6 * B, 100.0}}); !miss.empty()) {
        std::fprintf(stderr, "bridge of 2 bars: %s\n", miss.c_str());
        return 1;
    }
    CHECK(cut.value().result.timeMap.tempos().size() == 3);
    // Placed so short that not even the first change is reached: one tempo point.
    Composition late = bridgeSong(false);
    late.timeMap.setTempo(11 * B, 84.0);
    auto none = adaptToTemplate(late, form({tsec("bridge", "bridge", 2, 0.6)}));
    CHECK(none.ok() && none.value().result.timeMap.tempos().size() == 1 && bpmIs(none.value().result.timeMap.bpmAt(2 * B - 1), 100.0));
    std::printf("placed bridge: 84 BPM at bar 13 beat 3, 100 BPM from bar 16; planted absolute-tick map refused\n");
    std::printf("template_tempo_check bridge: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(template_tempo_check, int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "bridge") return bridgeCase();
    // SC-001 / SC-002: intro 4, verse 4, outro 4, then a closing verse; the outro is placed at bars 8-11 of the result
    // and the verse after it starts back at 100 BPM.
    {
        const Composition s = song(true);
        const TimeMap before = s.timeMap;
        auto r = adaptToTemplate(s, form({tsec("intro", "intro", 4, 0.3), tsec("verse", "verse", 4, 0.5), tsec("outro", "outro", 4, 0.3),
                                          tsec("verse2", "verse", 4, 0.5)}));
        CHECK(r.ok());
        const auto& a = r.value();
        const TimeMap& tm = a.result.timeMap;
        CHECK(a.sections[2].sourceLabel == "outro");
        CHECK(bpmIs(tm.bpmAt(11 * B + Q), 90.0) && bpmIs(tm.bpmAt(11 * B + 2 * Q), 80.0) && bpmIs(tm.bpmAt(11 * B + 3 * Q), 70.0));  // 3 of 3
        CHECK(bpmIs(tm.bpmAt(0), 100.0) && bpmIs(tm.bpmAt(8 * B), 100.0) && bpmIs(tm.bpmAt(11 * B), 100.0));
        CHECK(bpmIs(tm.bpmAt(12 * B), 100.0) && bpmIs(tm.bpmAt(16 * B - 1), 100.0));  // the closing verse at its own tempo
        CHECK(tm.tempos().size() == 5);  // 100, 90, 80, 70, 100
        CHECK(sameTempos(s.timeMap, before));  // the original is untouched
        bool carriedNotice = false, droppedNotice = false;
        for (const auto& n : a.notices) {
            if (n.find("3 tempo change(s) carried") != std::string::npos) carriedNotice = true;
            if (n.find("dropped") != std::string::npos && n.find("tempo") != std::string::npos) droppedNotice = true;
        }
        CHECK(carriedNotice && !droppedNotice);
        std::printf("placed outro: 90/80/70 BPM at bar 12 beats 2-4, the rest at 100 BPM; original map unchanged (%zu points)\n", before.tempos().size());
    }
    // The outro placed first and twice as long (two repeats): each repeat carries the ramp; a 6-bar outro cuts the
    // second repeat after 2 bars, so its ramp (in the source's last bar) is not placed.
    {
        const Composition s = song(true);
        auto twice = adaptToTemplate(s, form({tsec("outro", "outro", 8, 0.3), tsec("verse", "verse", 4, 0.5)}));
        CHECK(twice.ok());
        const TimeMap& t2 = twice.value().result.timeMap;
        CHECK(bpmIs(t2.bpmAt(3 * B + 3 * Q), 70.0) && bpmIs(t2.bpmAt(4 * B), 100.0) && bpmIs(t2.bpmAt(7 * B + 3 * Q), 70.0) && bpmIs(t2.bpmAt(8 * B), 100.0));
        auto cut = adaptToTemplate(s, form({tsec("outro", "outro", 6, 0.3), tsec("verse", "verse", 4, 0.5)}));
        CHECK(cut.ok());
        const TimeMap& t3 = cut.value().result.timeMap;
        CHECK(bpmIs(t3.bpmAt(3 * B + 3 * Q), 70.0) && bpmIs(t3.bpmAt(4 * B), 100.0) && bpmIs(t3.bpmAt(6 * B - 1), 100.0) && t3.tempos().size() == 5);  // 100, 90, 80, 70, 100
    }
    // SC-003: a single-tempo song keeps one tempo point.
    {
        auto r = adaptToTemplate(song(false), form({tsec("intro", "intro", 4, 0.3), tsec("outro", "outro", 8, 0.3)}));
        CHECK(r.ok() && r.value().result.timeMap.tempos().size() == 1 && bpmIs(r.value().result.timeMap.bpmAt(0), 100.0));
    }
    std::printf("template_tempo_check: OK\n");
    return 0;
}
