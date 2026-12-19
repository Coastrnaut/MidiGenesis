// MG-1471: located line clash report. A planted song of three 4-bar sections (a, b, c): a pad note held from a's last
// bar into b against the lead's first note in b (a boundary clash), a unison and two octave doublings in b, an in-section
// clash in b, a drum note that would clash if it were pitched, two clashing notes of one part, and touching notes.
// Test: backlog.cap_0148.ac01_locate_line_clashe_across_section_bo
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/line_clashes.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

Track track(const std::string& name, TrackRole role, int channel) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

void add(Track& t, const Composition& c, int bar, int beat, Tick len, int pitch) {
    t.notes.push_back({0, c.timeMap.barToTick(bar) + beat * c.timeMap.ticksPerBeat(bar), len, pitch, 90});
}

Composition planted() {
    Composition c;
    c.sections = {{"a", "verse", 0, 4}, {"b", "chorus", 4, 4}, {"c", "outro", 8, 4}};
    const Tick beat = c.timeMap.ticksPerBeat(0);
    Track pad = track("Pad", TrackRole::Pad, 0), lead = track("Lead", TrackRole::Lead, 1), bass = track("Bass", TrackRole::Bass, 2),
          strings = track("Strings", TrackRole::Strings, 3), kit = track("Kit", TrackRole::Drums, kPercussionChannel);
    add(pad, c, 3, 0, c.timeMap.barToTick(5) - c.timeMap.barToTick(3), 60);  // held over the a -> b boundary
    add(lead, c, 4, 0, beat, 61);                                             // boundary clash with the pad
    add(kit, c, 4, 0, beat, 62);                                              // drums: never compared
    add(lead, c, 6, 0, beat, 64);
    add(bass, c, 6, 0, beat, 64);     // unison doubling with the lead
    add(strings, c, 6, 0, beat, 52);  // octave doubling with the lead and the bass
    add(lead, c, 7, 1, beat, 67);
    add(strings, c, 7, 1, beat, 66);  // in-section clash (bar 8 beat 2)
    add(lead, c, 9, 0, beat, 72);
    add(lead, c, 9, 0, beat, 73);     // same part: not a clash between lines
    add(strings, c, 10, 0, beat, 70);
    add(bass, c, 10, 1, beat, 71);    // touching, not overlapping
    c.tracks = {pad, lead, bass, strings, kit};
    return c;
}

int run() {
    const ClashReport r = lineClashes(planted());
    CHECK(r.clashes == 2 && r.unisonDoublings == 1 && r.octaveDoublings == 2 && r.findings.size() == 5);
    const LineFinding& b = r.findings[0];
    CHECK(b.kind == LineFindingKind::Clash && b.partA == "Pad" && b.partB == "Lead" && b.pitchA == 60 && b.pitchB == 61);
    CHECK(b.bar == 5 && b.beat == 1 && b.section == "b" && b.sectionA == "a" && b.sectionB == "b" && b.boundary);
    CHECK(b.fromSection == "a" && b.toSection == "b" && b.interval == "minor second");
    const LineFinding& u = r.findings[1];
    CHECK(u.kind == LineFindingKind::UnisonDoubling && u.partA == "Lead" && u.partB == "Bass" && u.bar == 7 && u.beat == 1 && !u.boundary);
    CHECK(r.findings[2].kind == LineFindingKind::OctaveDoubling && r.findings[2].partB == "Strings" && r.findings[2].interval == "octave");
    CHECK(r.findings[3].kind == LineFindingKind::OctaveDoubling && r.findings[3].partA == "Bass");
    const LineFinding& in = r.findings[4];
    CHECK(in.kind == LineFindingKind::Clash && in.bar == 8 && in.beat == 2 && in.section == "b" && !in.boundary);
    const std::string text = lineClashText(r);
    CHECK(text.find("clash bar 5 beat 1 (a -> b): Pad C4 against Lead C#4 (minor second)\n") == 0);
    CHECK(text.find("unison doubling bar 7 beat 1 (b): Lead E4 against Bass E4 (unison)\n") != std::string::npos);
    CHECK(text.find("octave doubling bar 7 beat 1 (b): Lead E4 against Strings E3 (octave)\n") != std::string::npos);
    CHECK(text.find("clash bar 8 beat 2 (b): Lead G4 against Strings F#4 (minor second)\n") != std::string::npos);
    CHECK(text.find("clashes: 2, unison doublings: 1, octave doublings: 2\n") != std::string::npos);
    // every finding is located (SC-002)
    for (const auto& f : r.findings) CHECK(f.bar >= 1 && f.beat >= 1 && !f.section.empty());
    // deterministic
    CHECK(lineClashes(planted()).findings == r.findings);
    // no sections: located as "(none)", never a boundary
    Composition flat = planted();
    flat.sections.clear();
    const ClashReport rf = lineClashes(flat);
    CHECK(rf.clashes == 2 && rf.findings[0].section == "(none)" && !rf.findings[0].boundary);
    // an empty song
    const ClashReport re = lineClashes(Composition{});
    CHECK(re.findings.empty() && re.clashes == 0 && lineClashText(re) == "clashes: 0, unison doublings: 0, octave doublings: 0\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(line_clashes_check, int, char**) {
    if (run() != 0) return 1;
    std::printf("line_clashes_check: OK\n");
    return 0;
}
