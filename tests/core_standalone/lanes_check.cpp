// Qt-free lanes check (MG-3580..3584): links only mg_core. One section per feature.
//   MG-3580 stable lane IDs: lane references by name and by "id:<n>", ambiguity refused, lock refusals carry the ID.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/lock_check.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

Track lane(Composition& c, const std::string& name, TrackRole role, int channel, int program) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    return t;
}

Note note(Composition& c, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

// Four tracks: Guitar (id 1), Bass (id 2), Guitar (id 3), and a track literally named "id:2" (id 4).
Composition twoGuitars() {
    Composition c;
    c.title = "lanes";
    c.tracks.push_back(lane(c, "Guitar", TrackRole::Guitar, 0, 29));
    c.tracks.push_back(lane(c, "Bass", TrackRole::Bass, 1, 33));
    c.tracks.push_back(lane(c, "Guitar", TrackRole::Guitar, 2, 30));
    c.tracks.push_back(lane(c, "id:2", TrackRole::Other, 3, 0));
    return c;
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int mg3580References() {
    const Composition c = twoGuitars();
    // unique name
    auto bass = findLane(c, "Bass");
    CHECK(bass.ok() && bass.value() == 1);
    // shared name: refused, both listed in stored order
    auto guitar = findLane(c, "Guitar");
    CHECK(!guitar.ok());
    CHECK(guitar.error().code == "lane.ambiguous");
    CHECK(contains(guitar.error().message, "'Guitar' (id 1), 'Guitar' (id 3)"));
    CHECK(contains(guitar.error().message, "id:<n>"));
    // by ID
    auto third = findLane(c, "id:3");
    CHECK(third.ok() && third.value() == 2);
    // a track literally named "id:2" wins over the ID reference
    auto literal = findLane(c, "id:2");
    CHECK(literal.ok() && literal.value() == 3);
    // malformed ID references are names, and unknown
    for (const char* bad : {"id:03", "id:+3", "id:", "id:x", "id:-1", "id:99999999999999999999999", "Nothing", ""})
        CHECK(!findLane(c, bad).ok() && findLane(c, bad).error().code == "lane.unknown");
    CHECK(!findLane(c, "id:0").ok());
    CHECK(!findLane(c, "id:77").ok());
    // a repeated ID names none of its tracks
    Composition damaged = c;
    damaged.tracks[1].id = 3;
    auto repeated = findLane(damaged, "id:3");
    CHECK(!repeated.ok() && repeated.error().code == "lane.unknown" && contains(repeated.error().message, "more than one track"));
    CHECK(!laneIdUsable(damaged, 1) && !laneIdUsable(damaged, 2) && laneIdUsable(damaged, 0));
    // labels
    CHECK(laneLabel(c, 1) == "'Bass'");
    CHECK(laneLabel(c, 0) == "'Guitar' (id 1)");
    Composition unnamed = c;
    unnamed.tracks[1].name.clear();
    CHECK(laneLabel(unnamed, 1) == "'' (id 2)");
    return 0;
}

int mg3580LockText() {
    // Two "Bass" tracks, only the second locked; a unique "Lead" locked too.
    Composition c;
    c.title = "locks";
    c.tracks.push_back(lane(c, "Bass", TrackRole::Bass, 0, 33));
    c.tracks.push_back(lane(c, "Bass", TrackRole::Bass, 1, 34));
    c.tracks.push_back(lane(c, "Lead", TrackRole::Lead, 2, 80));
    for (auto& t : c.tracks) t.notes.push_back(note(c, 0, kBar, 40));
    c.tracks[1].locked = true;
    c.tracks[2].locked = true;
    const std::string secondId = std::to_string(c.tracks[1].id);

    // the unlocked Bass may change
    Composition other = c;
    other.tracks[0].notes[0].pitch = 41;
    CHECK(orch::checkLocksBeforeSaving(c, other).ok());

    // the locked Bass is named with its ID
    Composition second = c;
    second.tracks[1].program = 35;
    auto refused = orch::checkLocksBeforeSaving(c, second);
    CHECK(!refused.ok() && refused.error().code == "locks.refused");
    CHECK(contains(refused.error().message, "track 'Bass' (id " + secondId + ") is locked ("));

    // a uniquely named track keeps the MG-3558 wording
    Composition lead = c;
    lead.tracks[2].program = 81;
    auto leadRefused = orch::checkLocksBeforeSaving(c, lead);
    CHECK(!leadRefused.ok() && contains(leadRefused.error().message, "track 'Lead' is locked ("));
    CHECK(!contains(leadRefused.error().message, "'Lead' (id"));

    // a locked note on the first (unlocked) Bass names that track with its ID
    Composition noteLocked = c;
    noteLocked.tracks[0].notes[0].locked = true;
    Composition moved = noteLocked;
    moved.tracks[0].notes[0].pitch = 45;
    auto noteRefused = orch::checkLocksBeforeSaving(noteLocked, moved);
    CHECK(!noteRefused.ok());
    CHECK(contains(noteRefused.error().message, "of track 'Bass' (id " + std::to_string(c.tracks[0].id) + ")"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(lanes_check) {
    if (mg3580References() != 0) return 1;
    if (mg3580LockText() != 0) return 1;
    std::printf("lanes_check: OK\n");
    return 0;
}
