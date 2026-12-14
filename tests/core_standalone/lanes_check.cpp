// Qt-free lanes check (MG-3580..3584): links only mg_core. One section per feature.
//   MG-3580 stable lane IDs: lane references by name and by "id:<n>", ambiguity refused, lock refusals carry the ID.
//   MG-3581 empty lanes and 32-lane layouts: save/reopen and export keep empty lanes, import keeps them with keepEmptyLanes
//           (and gives the old result without it), layouts of 32 accepted and 33 refused, no other lane limit.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/midi/smf.h"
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

// 27 lanes like a funk chart: lane 1 drums, lanes 2..26 melodic (instrument = lane number), lane 27 an empty "percussion"
// lane with instrument 1 (no channel event at all on export); lane 5 is empty too. Every other lane has one note per bar.
Composition chart27() {
    Composition c;
    c.title = "chart 27";
    std::vector<LaneSpec> specs;
    specs.push_back({"Kit", TrackRole::Drums, 0});
    for (int k = 2; k <= 26; ++k) specs.push_back({"Lane " + std::to_string(k), TrackRole::Other, k});
    specs.push_back({"percussion", TrackRole::Percussion, 0});
    if (!declareLanes(c, specs).ok()) return c;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (i == 4 || i == 26) continue;
        for (int bar = 0; bar < 2; ++bar) c.tracks[i].notes.push_back(note(c, bar * kBar, kBar / 2, i == 0 ? 36 : 48 + static_cast<int>(i)));
    }
    return c;
}

int mg3581RoundTrip() {
    const Composition c = chart27();
    CHECK(c.tracks.size() == 27);
    // save and reopen keep every lane, empty ones included
    auto reopened = compositionFromJson(toJson(c));
    CHECK(reopened.ok());
    CHECK(reopened.value().tracks.size() == 27);
    for (std::size_t i = 0; i < 27; ++i) {
        CHECK(reopened.value().tracks[i].id == c.tracks[i].id);
        CHECK(reopened.value().tracks[i].name == c.tracks[i].name);
    }
    CHECK(reopened.value().tracks[4].notes.empty() && reopened.value().tracks[26].notes.empty());
    // export writes the conductor plus 27 named tracks
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto file = midi::readSmf(bytes);
    CHECK(file.ok());
    CHECK(file.value().tracks.size() == 28);
    // import with keepEmptyLanes: 27 lanes, same names and order, lanes 5 and 27 empty
    midi::ImportReport kept;
    midi::ImportOptions keep;
    keep.keepEmptyLanes = true;
    auto withLanes = midi::smfToComposition(file.value(), kept, keep);
    CHECK(withLanes.ok());
    CHECK(withLanes.value().tracks.size() == 27);
    for (std::size_t i = 0; i < 27; ++i) CHECK(withLanes.value().tracks[i].name == c.tracks[i].name);
    CHECK(withLanes.value().tracks[4].notes.empty() && withLanes.value().tracks[4].controls.empty());
    CHECK(withLanes.value().tracks[4].program == 5 && withLanes.value().tracks[4].channel == c.tracks[4].channel);
    CHECK(withLanes.value().tracks[26].notes.empty());
    CHECK(withLanes.value().tracks[26].role == TrackRole::Percussion && withLanes.value().tracks[26].channel == kPercussionChannel);
    // without the option: the old result, 25 lanes, and the same document as the two-argument import
    midi::ImportReport plainReport, defaultReport;
    auto plain = midi::smfToComposition(file.value(), plainReport);
    auto byDefault = midi::smfToComposition(file.value(), defaultReport, midi::ImportOptions{});
    CHECK(plain.ok() && byDefault.ok());
    CHECK(plain.value().tracks.size() == 25);
    CHECK(toJson(plain.value()).dump() == toJson(byDefault.value()).dump());
    return 0;
}

int mg3581Layouts() {
    // 32 lanes accepted, with distinct non-zero IDs in order, empty, duplicate names allowed
    Composition c;
    std::vector<LaneSpec> specs;
    for (int k = 0; k < 32; ++k) specs.push_back({k % 2 == 0 ? "Horn" : "Lane " + std::to_string(k), k == 0 ? TrackRole::Drums : TrackRole::Brass, k == 0 ? 0 : 56 + k % 8});
    auto ids = declareLanes(c, specs);
    CHECK(ids.ok() && ids.value().size() == 32 && c.tracks.size() == 32);
    for (std::size_t i = 0; i < 32; ++i) {
        CHECK(c.tracks[i].id == ids.value()[i] && c.tracks[i].id != 0);
        CHECK(laneIdUsable(c, i));
        CHECK(c.tracks[i].name == specs[i].name && c.tracks[i].role == specs[i].role && c.tracks[i].program == specs[i].program);
        CHECK(c.tracks[i].notes.empty() && c.tracks[i].controls.empty());
        CHECK(c.tracks[i].channel >= 0 && c.tracks[i].channel <= 15);
    }
    CHECK(c.tracks[0].channel == kPercussionChannel);
    // 33 refused, song unchanged
    const std::string before = toJson(c).dump();
    specs.push_back({"one too many", TrackRole::Other, 0});
    Composition fresh;
    auto tooMany = declareLanes(fresh, specs);
    CHECK(!tooMany.ok() && tooMany.error().code == "lane.too_many" && fresh.tracks.empty());
    // an instrument outside 1..128 refused, song unchanged
    auto bad = declareLanes(c, {{"Lead", TrackRole::Lead, 60}, {"Wrong", TrackRole::Lead, 128}});
    CHECK(!bad.ok() && bad.error().code == "lane.invalid" && contains(bad.error().message, "lane 2 'Wrong'"));
    CHECK(toJson(c).dump() == before);
    // zero lanes accepted, nothing added
    auto none = declareLanes(c, {});
    CHECK(none.ok() && none.value().empty() && toJson(c).dump() == before);

    // no other lane limit: 32 lanes with notes validate without errors ...
    for (auto& t : c.tracks) t.notes.push_back(note(c, 0, kBar, t.role == TrackRole::Drums ? 36 : 60));
    CHECK(!hasErrors(validateComposition(c)));
    // ... and 32 locked lanes that all change are refused; the text names eight and counts the rest
    Composition locked = c;
    for (auto& t : locked.tracks) t.locked = true;
    Composition changed = locked;
    for (auto& t : changed.tracks) t.notes[0].velocity = 64;
    auto refused = orch::checkLocksBeforeSaving(locked, changed);
    CHECK(!refused.ok() && refused.error().code == "locks.refused");
    CHECK(contains(refused.error().message, "and 24 more."));
    return 0;
}

}  // namespace

MG_TEST_MAIN(lanes_check) {
    if (mg3580References() != 0) return 1;
    if (mg3580LockText() != 0) return 1;
    if (mg3581RoundTrip() != 0) return 1;
    if (mg3581Layouts() != 0) return 1;
    std::printf("lanes_check: OK\n");
    return 0;
}
