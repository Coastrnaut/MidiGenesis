// MG-3834: the drum fill before a section (core). The preview leaves the song alone and changes only the drum part's
// notes that start in the bar before the section; commit equals the preview and is refused on another song; every
// refusal has its code and leaves the song byte-identical.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/arrange/section_fill.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {
constexpr Tick kBar = 1920;

std::string json(const Composition& c) { return toJson(c).dump(); }

// verse bars 1-4, chorus bars 5-8; bass, a drum part and a percussion part.
Composition song() {
    Composition c;
    c.sections = {Section{"verse", "verse", 0, 4, 0.5, 0.5, false}, Section{"chorus", "chorus", 4, 4, 0.9, 0.5, false}};
    const auto add = [&](const char* name, TrackRole role, int channel, const char* engine, int pitch) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = channel;
        t.engine = engine;
        for (int b = 0; b < 8; ++b)
            for (int q = 0; q < 4; ++q) t.notes.push_back({c.allocateId(), b * kBar + q * 480, 240, pitch, 90});
        c.tracks.push_back(t);
    };
    add("Bass", TrackRole::Bass, 0, "bass_root_fifth", 36);
    add("Kit", TrackRole::Drums, 9, "drums_rock", 38);
    add("Shaker", TrackRole::Percussion, 9, "", 70);
    return c;
}

std::string codeOf(const Composition& c, const SectionFillRequest& r) {
    const std::string before = json(c);
    auto p = previewSectionFill(c, r);
    if (json(c) != before) return "song changed";
    return p.ok() ? "" : p.error().code;
}

int fillOnlyThatBar() {
    const Composition base = song();
    const std::string before = json(base);
    const SectionFillRequest r{1, base.tracks[1].id, 3};
    auto p = previewSectionFill(base, r);
    CHECK(p.ok());
    CHECK(json(base) == before);
    CHECK(p->bar == 4 && p->section == "chorus" && p->part == "Kit");
    CHECK(p->removed == 4 && p->added > 0 && p->keptLocked == 0);
    CHECK(p->result.sections == base.sections && p->result.tracks.size() == base.tracks.size());
    CHECK(p->result.tracks[0] == base.tracks[0] && p->result.tracks[2] == base.tracks[2]);
    const Track& kit = p->result.tracks[1];
    CHECK(kit.engine == "drums_rock");
    std::vector<Note> outsideBefore, outsideAfter;
    int inBar = 0;
    for (const Note& n : base.tracks[1].notes)
        if (n.start < 3 * kBar || n.start >= 4 * kBar) outsideBefore.push_back(n);
    for (const Note& n : kit.notes) {
        if (n.start < 3 * kBar || n.start >= 4 * kBar) outsideAfter.push_back(n);
        else ++inBar;
    }
    CHECK(outsideBefore == outsideAfter);
    CHECK(inBar == p->added);
    CHECK(p->text().find("Drum fill in bar 4, before chorus.") != std::string::npos);
    CHECK(p->text().find("Notes removed: 4.") != std::string::npos);
    // The same request gives the same fill; commit is exactly the preview; another song is refused.
    CHECK(json(previewSectionFill(base, r)->result) == json(p->result));
    // Another variation number gives another fill.
    CHECK(json(previewSectionFill(base, {1, base.tracks[1].id, 4}).value().result) != json(p->result));
    Composition c = base;
    CHECK(commitSectionFill(c, p.value()).ok());
    CHECK(json(c) == json(p->result));
    const std::string kept = json(c);
    const Status stale = commitSectionFill(c, p.value());
    CHECK(!stale.ok() && stale.error().code == "fill.stale_preview" && json(c) == kept);
    // The same fill again changes nothing: refused.
    CHECK(codeOf(c, r) == "fill.unchanged");
    return 0;
}

int locks() {
    Composition c = song();
    const StableId kit = c.tracks[1].id;
    // One locked hit in the bar stays and is counted.
    c.tracks[1].notes[13].locked = true;  // bar 4, beat 2
    const Note accent = c.tracks[1].notes[13];
    auto p = previewSectionFill(c, {1, kit, 1});
    CHECK(p.ok() && p->keptLocked == 1 && p->removed == 3);
    bool there = false;
    for (const Note& n : p->result.tracks[1].notes) there = there || n == accent;
    CHECK(there);
    CHECK(p->text().find("Locked notes kept in the bar: 1.") != std::string::npos);
    // Locked part, locked section, a region lock over a part of the bar.
    Composition part = song();
    part.tracks[1].locked = true;
    CHECK(codeOf(part, {1, kit, 1}) == "regen.locked");
    CHECK(defaultDrumPart(part) == part.tracks[2].id);
    Composition section = song();
    section.sections[0].locked = true;
    CHECK(codeOf(section, {1, kit, 1}) == "regen.locked");
    Composition region = song();
    RegionLock l;
    l.id = "rl1";
    l.start = 3 * kBar;
    l.end = 3 * kBar + 480;
    l.kinds = kRegionNotes;
    l.reason = "groove approved";
    CHECK(setRegionLocks(region, {l}).ok());
    CHECK(codeOf(region, {1, kit, 1}) == "regen.locked");
    auto named = previewSectionFill(region, {1, kit, 1});
    CHECK(named.error().message.find("groove approved") != std::string::npos);
    return 0;
}

int refusals() {
    const Composition c = song();
    const StableId kit = c.tracks[1].id;
    CHECK(codeOf(c, {7, kit, 1}) == "fill.section");
    CHECK(codeOf(c, {0, kit, 1}) == "fill.no_bar_before");
    CHECK(codeOf(c, {1, c.tracks[0].id, 1}) == "fill.not_drums");
    CHECK(codeOf(c, {1, 9999, 1}) == "fill.not_drums");
    Composition none = song();
    none.tracks.resize(1);
    CHECK(codeOf(none, {1, none.tracks[0].id, 1}) == "fill.no_drum_part");
    CHECK(drumParts(none).empty() && defaultDrumPart(none) == 0);
    CHECK(drumParts(c).size() == 2 && defaultDrumPart(c) == kit);
    return 0;
}
}  // namespace

MG_TEST_MAIN(section_fill_check) {
    if (fillOnlyThatBar() || locks() || refusals()) return 1;
    std::printf("section_fill_check: OK\n");
    return 0;
}
