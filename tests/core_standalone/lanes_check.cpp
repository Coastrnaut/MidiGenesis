// Qt-free lanes check (MG-3580..3584): links only mg_core. One section per feature.
//   MG-3580 stable lane IDs: lane references by name and by "id:<n>", ambiguity refused, lock refusals carry the ID.
//   MG-3581 empty lanes and 32-lane layouts: save/reopen and export keep empty lanes, import keeps them with keepEmptyLanes
//           (and gives the old result without it), layouts of 32 accepted and 33 refused, no other lane limit.
//   MG-3582 channel allocation at export: 30 independent lanes fit 2 ports and 32 need 3, sharing only when compatible,
//           safe document channels kept, source routes replayed and saved only when set.
//   MG-3583 independent lane locks: one of two same-named lanes locked by ID, edits checked per lane, the lock summary
//           names shared-name lanes by ID (only then), locks kept through reopen and per-port songs.
//   MG-3584 the 32-lane round trip: one song through declare, edit, lock, reopen, lock check, channel plan, per-port songs,
//           MIDI write, read and import, keeping IDs, names, empty lanes and locks wherever they exist.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/export/channel_plan.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"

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

// MG-3582 helpers: n melodic lanes, all document channel 0, instrument = lane number, one note each (key differs per lane).
Composition melodicLanes(int n) {
    Composition c;
    c.title = "melodic";
    for (int k = 0; k < n; ++k) {
        Track t = lane(c, "M" + std::to_string(k + 1), TrackRole::Other, 0, k);
        t.notes.push_back(note(c, 0, kBar, 40 + k));
        c.tracks.push_back(t);
    }
    return c;
}

// The channels of the channel events in a written port song, per file track (conductor first).
std::vector<std::vector<int>> writtenChannels(const Composition& song) {
    std::vector<std::vector<int>> out;
    auto file = midi::readSmf(midi::writeSmf(midi::compositionToSmf(song)));
    if (!file.ok()) return out;
    for (const auto& tr : file.value().tracks) {
        std::vector<int> chans;
        for (const auto& e : tr.events)
            if (!e.isMeta() && !e.isSysEx()) chans.push_back(e.channel());
        out.push_back(chans);
    }
    return out;
}

int mg3582Ports() {
    using namespace mg::exporter;
    // 30 independent melodic lanes: 2 ports, 15 each, no drum channel, no share
    const Composition thirty = melodicLanes(30);
    auto two = planChannels(thirty, {2, false});
    CHECK(two.ok());
    CHECK(two.value().ports == 2 && two.value().shares.empty() && two.value().routes.size() == 30);
    int perPort[2] = {0, 0};
    for (const auto& r : two.value().routes) {
        CHECK(r.channel != kPercussionChannel && r.channel >= 0 && r.channel <= 15 && !r.shared);
        ++perPort[r.port];
    }
    CHECK(perPort[0] == 15 && perPort[1] == 15);
    CHECK(two.value().routes[0].port == 0 && two.value().routes[0].channel == 0);  // the document channel is kept first
    // 32: refused with 2 ports, naming 3 and the first lane that did not fit; 3 ports hold 15, 15, 2
    const Composition all = melodicLanes(32);
    auto refused = planChannels(all, {2, false});
    CHECK(!refused.ok() && refused.error().code == "export.channels.needs_ports");
    CHECK(contains(refused.error().message, "need 3 ports") && contains(refused.error().message, "'M31'"));
    auto three = planChannels(all, {3, false});
    CHECK(three.ok() && three.value().ports == 3 && three.value().shares.empty());
    // one port by default: 16 independent lanes refused
    CHECK(!planChannels(melodicLanes(16)).ok());
    CHECK(planChannels(melodicLanes(15)).ok());
    // per-port songs: only their lanes, in song order, planned channels, IDs, names and locks kept
    Composition lockedAll = all;
    lockedAll.tracks[31].locked = true;
    auto plan = planChannels(lockedAll, {3, false});
    CHECK(plan.ok());
    const auto songs = portSongs(lockedAll, plan.value());
    CHECK(songs.size() == 3);
    CHECK(songs[0].tracks.size() == 15 && songs[1].tracks.size() == 15 && songs[2].tracks.size() == 2);
    std::size_t next = 0;
    for (int p = 0; p < 3; ++p) {
        for (const auto& t : songs[p].tracks) {
            const auto& r = plan.value().routes[next];
            CHECK(r.port == p && t.id == lockedAll.tracks[next].id && t.name == lockedAll.tracks[next].name);
            CHECK(t.channel == r.channel && t.locked == lockedAll.tracks[next].locked && t.notes == lockedAll.tracks[next].notes);
            ++next;
        }
        CHECK(songs[p].title == lockedAll.title);
        // the written file carries exactly the planned channels, track by track
        const auto chans = writtenChannels(songs[p]);
        CHECK(chans.size() == songs[p].tracks.size() + 1);
        for (std::size_t k = 0; k < songs[p].tracks.size(); ++k)
            for (int ch : chans[k + 1]) CHECK(ch == songs[p].tracks[k].channel);
    }
    CHECK(next == 32 && songs[2].tracks.back().locked);
    // no lanes: one empty port; an invalid document channel and zero ports refused
    Composition empty;
    auto none = planChannels(empty);
    CHECK(none.ok() && none.value().ports == 1 && none.value().routes.empty());
    Composition invalid = melodicLanes(2);
    invalid.tracks[1].channel = 16;
    CHECK(!planChannels(invalid).ok() && planChannels(invalid).error().code == "export.channels.invalid");
    CHECK(!planChannels(thirty, {0, false}).ok() && planChannels(thirty, {0, false}).error().code == "export.channels.invalid");
    return 0;
}

int mg3582Sharing() {
    using namespace mg::exporter;
    // 17 lanes; lanes 16 and 17 copy the instrument of lanes 1 and 2 and play other keys: they share on one port
    auto doubled = [] {
        Composition c = melodicLanes(15);
        Track a = lane(c, "Double 1", TrackRole::Other, 0, 0);
        a.notes.push_back(note(c, 0, kBar, 80));
        Track b = lane(c, "Double 2", TrackRole::Other, 0, 1);
        b.notes.push_back(note(c, 0, kBar, 81));
        c.tracks.push_back(a);
        c.tracks.push_back(b);
        return c;
    };
    const Composition ok = doubled();
    auto shared = planChannels(ok);
    CHECK(shared.ok() && shared.value().ports == 1 && shared.value().shares.size() == 2);
    CHECK(shared.value().routes[15].shared && shared.value().routes[15].channel == shared.value().routes[0].channel);
    CHECK(shared.value().routes[16].shared && shared.value().routes[16].channel == shared.value().routes[1].channel);
    CHECK(contains(shared.value().shares[0], "'M1' and 'Double 1' share port 1 channel"));
    // a bend on lane 16 makes it incompatible: one port refused, two accepted without a share for it
    Composition bent = doubled();
    bent.tracks[15].controls.push_back({0, ControlType::PitchBend, 0, 1024});
    auto bentOne = planChannels(bent);
    CHECK(!bentOne.ok() && bentOne.error().code == "export.channels.needs_ports" && contains(bentOne.error().message, "need 2 ports"));
    auto bentTwo = planChannels(bent, {2, false});
    CHECK(bentTwo.ok() && bentTwo.value().routes[15].port == 1 && !bentTwo.value().routes[15].shared);
    // a note of lane 2's key while lane 2's note sounds: refused
    Composition clash = doubled();
    clash.tracks[16].notes.push_back(note(clash, kBar / 2, kBar, clash.tracks[1].notes[0].pitch));
    CHECK(!planChannels(clash).ok());
    // the same key right after lane 2's note ends is fine
    Composition after = doubled();
    after.tracks[16].notes.push_back(note(after, kBar, kBar, after.tracks[1].notes[0].pitch));
    CHECK(planChannels(after).ok());
    // compatibility itself
    CHECK(lanesCompatible(ok.tracks[0], ok.tracks[15]));
    CHECK(!lanesCompatible(ok.tracks[0], ok.tracks[1]));          // instruments differ
    CHECK(!lanesCompatible(bent.tracks[0], bent.tracks[15]));     // controls differ
    // a second drum lane that clashes with the first goes to the next port's drum channel
    Composition drums;
    Track k1 = lane(drums, "Kit", TrackRole::Drums, kPercussionChannel, 0);
    k1.notes.push_back(note(drums, 0, kBar, 36));
    Track k2 = lane(drums, "Kit 2", TrackRole::Drums, kPercussionChannel, 0);
    k2.notes.push_back(note(drums, 0, kBar, 36));
    drums.tracks = {k1, k2};
    auto kits = planChannels(drums, {2, false});
    CHECK(kits.ok() && kits.value().routes[1].port == 1 && kits.value().routes[1].channel == kPercussionChannel);
    return 0;
}

int mg3582KeepsSafeChannels() {
    using namespace mg::exporter;
    // drums on channel 10 plus 15 melodic lanes on distinct document channels (as MGL allocates them): unchanged, one port
    Composition c;
    Track kit = lane(c, "Drums", TrackRole::Drums, kPercussionChannel, 0);
    kit.notes.push_back(note(c, 0, kBar, 36));
    c.tracks.push_back(kit);
    int ch = 15;
    for (int k = 0; k < 15; ++k, --ch) {
        if (ch == kPercussionChannel) --ch;
        Track t = lane(c, "Part " + std::to_string(k + 1), TrackRole::Other, ch, k);
        t.notes.push_back(note(c, 0, kBar, 50 + k));
        c.tracks.push_back(t);
    }
    auto plan = planChannels(c);
    CHECK(plan.ok() && plan.value().ports == 1 && plan.value().shares.empty());
    for (std::size_t i = 0; i < c.tracks.size(); ++i) CHECK(plan.value().routes[i].channel == c.tracks[i].channel);
    // CHANNELS REPEAT with compatible repeated lanes: shared as written
    Composition rep = c;
    Track again = lane(rep, "Part 1 again", TrackRole::Other, c.tracks[1].channel, c.tracks[1].program);
    again.notes.push_back(note(rep, kBar, kBar, 90));
    rep.tracks.push_back(again);
    auto repPlan = planChannels(rep);
    CHECK(repPlan.ok() && repPlan.value().ports == 1 && repPlan.value().shares.size() == 1);
    CHECK(repPlan.value().routes.back().channel == c.tracks[1].channel && repPlan.value().routes.back().shared);
    return 0;
}

int mg3582SourceRoutes() {
    using namespace mg::exporter;
    // routes on two ports, two lanes deliberately on one channel with different instruments: replayed exactly
    Composition c = melodicLanes(4);
    c.tracks[0].sourcePort = 1;
    c.tracks[0].sourceChannel = 4;
    c.tracks[1].sourcePort = 1;
    c.tracks[1].sourceChannel = 4;
    c.tracks[2].sourcePort = 0;
    c.tracks[2].sourceChannel = 0;
    auto plan = planChannels(c, {2, true});
    CHECK(plan.ok() && plan.value().ports == 2);
    CHECK(plan.value().routes[0].replayed && plan.value().routes[0].port == 1 && plan.value().routes[0].channel == 4);
    CHECK(plan.value().routes[1].replayed && plan.value().routes[1].port == 1 && plan.value().routes[1].channel == 4);
    CHECK(plan.value().routes[1].shared);
    CHECK(plan.value().routes[2].port == 0 && plan.value().routes[2].channel == 0);
    CHECK(!plan.value().routes[3].replayed && !(plan.value().routes[3].port == 0 && plan.value().routes[3].channel == 0));
    // without replay the routes are ignored
    auto plain = planChannels(c);
    CHECK(plain.ok() && plain.value().ports == 1 && plain.value().shares.empty());
    // a source port beyond the allowed ports is refused
    auto tooFew = planChannels(c, {1, true});
    CHECK(!tooFew.ok() && tooFew.error().code == "export.channels.needs_ports" && contains(tooFew.error().message, "'M1'"));
    // saved and reopened with the routes; a song without routes has no "source" key
    auto reopened = compositionFromJson(toJson(c));
    CHECK(reopened.ok());
    CHECK(reopened.value().tracks[0].sourcePort == 1 && reopened.value().tracks[0].sourceChannel == 4);
    CHECK(reopened.value().tracks[3].sourcePort == -1 && reopened.value().tracks[3].sourceChannel == -1);
    CHECK(toJson(reopened.value()).dump() == toJson(c).dump());
    CHECK(!contains(toJson(melodicLanes(3)).dump(), "\"source\""));
    // half a route, or one out of range, makes the song unreadable
    Json half = toJson(melodicLanes(1));
    Json src = Json::object();
    src["port"] = 0;
    half["tracks"].mutArray()[0]["source"] = src;
    auto bad = compositionFromJson(half);
    CHECK(!bad.ok() && bad.error().code == "schema.range");
    src["channel"] = 16;
    half["tracks"].mutArray()[0]["source"] = src;
    CHECK(!compositionFromJson(half).ok());
    return 0;
}

// 32 melodic lanes with one note each; lanes 31 and 32 (indices 30, 31) are both named "Horn".
Composition hornPair() {
    Composition c = melodicLanes(32);
    c.tracks[30].name = "Horn";
    c.tracks[31].name = "Horn";
    return c;
}

int mg3583LockOne() {
    Composition c = hornPair();
    const std::string before = toJson(c).dump();
    // by the shared name: refused, unchanged
    auto byName = setLaneLock(c, "Horn", true);
    CHECK(!byName.ok() && byName.error().code == "lane.ambiguous" && toJson(c).dump() == before);
    CHECK(!setLaneLock(c, "Nobody", true).ok() && toJson(c).dump() == before);
    // by ID: only lane 32
    const StableId horn32 = c.tracks[31].id;
    auto byId = setLaneLock(c, "id:" + std::to_string(horn32), true);
    CHECK(byId.ok() && byId.value() == 31);
    int lockedCount = 0;
    for (const auto& t : c.tracks) lockedCount += t.locked ? 1 : 0;
    CHECK(lockedCount == 1 && c.tracks[31].locked && !c.tracks[30].locked);
    // the same state again: accepted, no change
    const std::string lockedJson = toJson(c).dump();
    CHECK(setLaneLock(c, "id:" + std::to_string(horn32), true).ok() && toJson(c).dump() == lockedJson);
    // editing lane 31 may be saved; editing lane 32 is refused and names it by ID
    Composition edit31 = c;
    edit31.tracks[30].notes[0].velocity = 50;
    CHECK(orch::checkLocksBeforeSaving(c, edit31).ok());
    Composition edit32 = c;
    edit32.tracks[31].notes[0].velocity = 50;
    auto refused = orch::checkLocksBeforeSaving(c, edit32);
    CHECK(!refused.ok() && contains(refused.error().message, "'Horn' (id " + std::to_string(horn32) + ")"));
    // reordering keeps the lock with the ID: lane 32 moved first, still locked, still protected
    Composition moved = c;
    std::rotate(moved.tracks.begin(), moved.tracks.begin() + 31, moved.tracks.end());
    CHECK(moved.tracks[0].id == horn32 && moved.tracks[0].locked);
    CHECK(orch::checkLocksBeforeSaving(c, moved).ok());
    Composition movedEdit = moved;
    movedEdit.tracks[0].notes[0].velocity = 50;
    CHECK(!orch::checkLocksBeforeSaving(c, movedEdit).ok());
    // unlock by ID
    CHECK(setLaneLock(c, "id:" + std::to_string(horn32), false).ok() && !c.tracks[31].locked);
    return 0;
}

// The stored lock summary as it was written before MG-3583 (tracks, notes, chords, sections, regions only when
// present). Reopening an older revision compares the stored blob byte for byte (ws.envelope.locks), so the summary
// must keep exactly these bytes (amendment 001).
Json preChangeLockSummary(const orch::LockSummary& l) {
    Json locks = Json::object();
    Json lt = Json::array(), ln = Json::array(), lc = Json::array(), ls = Json::array();
    for (const auto& t : l.tracks) lt.push(t);
    for (auto n : l.notes) ln.push(static_cast<std::uint64_t>(n));
    for (auto c : l.chords) lc.push(static_cast<std::uint64_t>(c));
    for (const auto& x : l.sections) ls.push(x);
    locks["tracks"] = lt;
    locks["notes"] = ln;
    locks["chords"] = lc;
    locks["sections"] = ls;
    if (!l.regions.empty()) {
        Json lr = Json::array();
        for (const auto& x : l.regions) lr.push(x);
        locks["regions"] = lr;
    }
    return locks;
}

int mg3583Summary() {
    // amendment 001: the stored summary is unchanged, also for a locked shared-name or empty-name lane
    Composition unique = melodicLanes(4);
    unique.tracks[2].locked = true;
    const auto uniqueSummary = orch::lockSummaryOf(unique);
    CHECK(uniqueSummary.tracks.size() == 1 && uniqueSummary.tracks[0] == "M3");
    CHECK(orch::lockSummaryToJson(uniqueSummary).dump() == preChangeLockSummary(uniqueSummary).dump());
    Composition on32 = hornPair();
    on32.tracks[31].locked = true;
    const auto s32 = orch::lockSummaryOf(on32);
    CHECK(s32.tracks.size() == 1 && s32.tracks[0] == "Horn");
    const std::string stored32 = orch::lockSummaryToJson(s32).dump();
    CHECK(stored32 == preChangeLockSummary(s32).dump());
    CHECK(!contains(stored32, "track_ids") && !contains(stored32, "track:id:"));
    // per-lane identity comes from the MG-829 identity keys ("trackid:<id>"), not from the stored summary
    CHECK(orch::lockedTrackKeys(on32) == std::set<std::string>{"trackid:" + std::to_string(on32.tracks[31].id)});
    Composition on31 = hornPair();
    on31.tracks[30].locked = true;
    CHECK(orch::lockedTrackKeys(on31) == std::set<std::string>{"trackid:" + std::to_string(on31.tracks[30].id)});
    CHECK(orch::lockedTrackKeys(on31) != orch::lockedTrackKeys(on32));
    // both Horns and an empty-name lane locked: three identity keys; the stored summary still has the old bytes
    Composition both = hornPair();
    both.tracks[30].locked = true;
    both.tracks[31].locked = true;
    both.tracks[0].name.clear();
    both.tracks[0].locked = true;
    const auto keys = orch::lockedTrackKeys(both);
    CHECK(keys.size() == 3 && keys.count("trackid:" + std::to_string(both.tracks[0].id)) == 1 &&
          keys.count("trackid:" + std::to_string(both.tracks[30].id)) == 1 &&
          keys.count("trackid:" + std::to_string(both.tracks[31].id)) == 1);
    const auto sb = orch::lockSummaryOf(both);
    CHECK(orch::lockSummaryToJson(sb).dump() == preChangeLockSummary(sb).dump());
    return 0;
}

int mg3583ReopenAndExport() {
    using namespace mg::exporter;
    Composition c = hornPair();
    for (std::size_t i : {std::size_t{1}, std::size_t{16}, std::size_t{31}}) c.tracks[i].locked = true;
    auto lockedIds = [](const Composition& song) {
        std::vector<StableId> ids;
        for (const auto& t : song.tracks)
            if (t.locked) ids.push_back(t.id);
        return ids;
    };
    const std::vector<StableId> expected = lockedIds(c);
    CHECK(expected.size() == 3);
    auto reopened = compositionFromJson(toJson(c));
    CHECK(reopened.ok() && lockedIds(reopened.value()) == expected);
    auto plan = planChannels(c, {3, false});
    CHECK(plan.ok());
    std::vector<StableId> fromPorts;
    for (const auto& song : portSongs(c, plan.value()))
        for (StableId id : lockedIds(song)) fromPorts.push_back(id);
    CHECK(fromPorts == expected);
    return 0;
}

// MG-3584: lane 1 "Kit" (drums), lanes 2..32 melodic with instrument = lane number; lane 2 "Bass", lanes 3/4 "Guitar",
// lanes 31/32 "Horn", lanes 6 and 20 empty, lane 10 with a bend; every other lane one note.
Composition roundTripSong() {
    Composition c;
    c.title = "round trip 32";
    std::vector<LaneSpec> specs;
    for (int k = 1; k <= 32; ++k) {
        std::string name = "Lane " + std::to_string(k);
        TrackRole role = TrackRole::Other;
        if (k == 1) { name = "Kit"; role = TrackRole::Drums; }
        if (k == 2) { name = "Bass"; role = TrackRole::Bass; }
        if (k == 3 || k == 4) name = "Guitar";
        if (k == 31 || k == 32) name = "Horn";
        specs.push_back({name, role, k == 1 ? 0 : k});
    }
    if (!declareLanes(c, specs).ok()) return c;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (i == 5 || i == 19) continue;
        c.tracks[i].notes.push_back(note(c, 0, kBar / 2, i == 0 ? 36 : 40 + static_cast<int>(i)));
    }
    c.tracks[9].controls.push_back({0, ControlType::PitchBend, 0, 2048});
    return c;
}

struct LaneState {
    StableId id;
    std::string name;
    bool empty;
    bool locked;
    bool operator==(const LaneState&) const = default;
};

std::vector<LaneState> snapshotOf(const std::vector<Track>& tracks) {
    std::vector<LaneState> out;
    for (const auto& t : tracks) out.push_back({t.id, t.name, t.notes.empty(), t.locked});
    return out;
}

int mg3584RoundTrip() {
    using namespace mg::exporter;
    // 1 declare
    Composition song = roundTripSong();
    CHECK(song.tracks.size() == 32);
    const StableId horn31 = song.tracks[30].id, horn32 = song.tracks[31].id;
    // 2 edit lane 31 by ID
    auto at31 = findLane(song, "id:" + std::to_string(horn31));
    CHECK(at31.ok() && at31.value() == 30);
    const auto beforeEdit = snapshotOf(song.tracks);
    song.tracks[at31.value()].notes.push_back(note(song, kBar, kBar / 2, 90));
    CHECK(snapshotOf(song.tracks) == beforeEdit);
    // 3 lock lane 32 by ID and lane 2 by its unique name
    CHECK(setLaneLock(song, "id:" + std::to_string(horn32), true).ok());
    CHECK(setLaneLock(song, "Bass", true).ok());
    CHECK(!setLaneLock(song, "Horn", true).ok());
    std::vector<LaneState> expected = snapshotOf(song.tracks);
    int lockedCount = 0;
    for (const auto& l : expected) lockedCount += l.locked ? 1 : 0;
    CHECK(lockedCount == 2 && expected[1].locked && expected[31].locked);
    CHECK(expected[5].empty && expected[19].empty);
    // 4 save and reopen
    auto reopened = compositionFromJson(toJson(song));
    CHECK(reopened.ok());
    const Composition& back = reopened.value();
    CHECK(snapshotOf(back.tracks) == expected);
    CHECK(back.tracks[9].controls == song.tracks[9].controls);
    // 5 the lock check on the reopened song: lane 31 may change, lane 32 may not
    Composition edit31 = back;
    edit31.tracks[30].notes[0].velocity = 40;
    CHECK(orch::checkLocksBeforeSaving(back, edit31).ok());
    Composition edit32 = back;
    edit32.tracks[31].notes[0].velocity = 40;
    auto refused = orch::checkLocksBeforeSaving(back, edit32);
    CHECK(!refused.ok() && contains(refused.error().message, "'Horn' (id " + std::to_string(horn32) + ")"));
    // 6 channel plan: 2 ports refused, 3 ports give 16, 15 and 1 lanes in song order with every ID, name, emptiness and lock
    auto twoPorts = planChannels(back, {2, false});
    CHECK(!twoPorts.ok() && twoPorts.error().code == "export.channels.needs_ports");
    auto plan = planChannels(back, {3, false});
    CHECK(plan.ok() && plan.value().ports == 3 && plan.value().shares.empty());
    const auto ports = portSongs(back, plan.value());
    CHECK(ports.size() == 3);
    CHECK(ports[0].tracks.size() == 16 && ports[1].tracks.size() == 15 && ports[2].tracks.size() == 1);
    std::vector<Track> joined;
    for (const auto& p : ports) joined.insert(joined.end(), p.tracks.begin(), p.tracks.end());
    CHECK(snapshotOf(joined) == expected);
    // 7 and 8: write, read and import each port file with empty lanes kept
    std::vector<Track> imported;
    for (const auto& p : ports) {
        auto file = midi::readSmf(midi::writeSmf(midi::compositionToSmf(p)));
        CHECK(file.ok());
        CHECK(file.value().tracks.size() == p.tracks.size() + 1);
        midi::ImportReport report;
        midi::ImportOptions keep;
        keep.keepEmptyLanes = true;
        auto in = midi::smfToComposition(file.value(), report, keep);
        CHECK(in.ok());
        imported.insert(imported.end(), in.value().tracks.begin(), in.value().tracks.end());
    }
    CHECK(imported.size() == 32);
    for (std::size_t i = 0; i < 32; ++i) {
        CHECK(imported[i].name == expected[i].name);
        CHECK(imported[i].notes.empty() == expected[i].empty);
    }
    bool bendKept = false;
    for (const auto& ev : imported[9].controls)
        if (ev.type == ControlType::PitchBend && ev.tick == 0 && ev.b == 2048) bendKept = true;
    CHECK(bendKept);
    // the MIDI reader limit stays 256 tracks
    CHECK(midi::ReadLimits{}.maxTracks == 256);
    return 0;
}

}  // namespace

MG_TEST_MAIN(lanes_check) {
    if (mg3580References() != 0) return 1;
    if (mg3580LockText() != 0) return 1;
    if (mg3581RoundTrip() != 0) return 1;
    if (mg3581Layouts() != 0) return 1;
    if (mg3582Ports() != 0) return 1;
    if (mg3582Sharing() != 0) return 1;
    if (mg3582KeepsSafeChannels() != 0) return 1;
    if (mg3582SourceRoutes() != 0) return 1;
    if (mg3583LockOne() != 0) return 1;
    if (mg3583Summary() != 0) return 1;
    if (mg3583ReopenAndExport() != 0) return 1;
    if (mg3584RoundTrip() != 0) return 1;
    std::printf("lanes_check: OK\n");
    return 0;
}
