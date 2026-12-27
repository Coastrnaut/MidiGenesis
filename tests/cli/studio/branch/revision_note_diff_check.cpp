// MG-1789 backlog.cap_0301.ac02_revision_note_diff_exact: `studio branch diff --notes` (the studio command family of the
// command line, on in-memory song workspaces) lists exactly the changed notes between two revisions and a note F1 per bar.
// Fixture: main = 8 bars of 4/4, one Lead track, two notes per bar. Branches forked from it: b changes one pitch in bar 3;
// c adds a note in bar 5 and removes one in bar 7; d changes one velocity in bar 2.
// Checks (SC-001..004): main->b lists 1 entry (modified, fields [pitch]) and bars 1-2, 4-8 have F1 1.0, bar 3 below;
// main->c lists 2 entries and only bars 5 and 7 are below 1.0; main->main lists none and every bar is 1.0; main->d lists 1
// entry (fields [velocity]) and every bar stays 1.0; without --notes the result has exactly the earlier keys and its dump
// equals a dump of those keys taken from the --notes result. Planted (in the test only, fed to the verdict):
// whole-bar-listing (every note of bar 3) and extra-note (one unchanged note added): both rejected.
// Offline: no provider, no network, read only. Prints "revision_note_diff_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/version_diff.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

constexpr mg::Tick kBar = 1920;

mg::Composition baseSong() {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 8; ++bar)
        for (int k = 0; k < 2; ++k) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = bar * kBar + k * 960;
            n.duration = 960;
            n.pitch = 60 + bar + k * 4;
            n.velocity = 90;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    return c;
}

// Note index i is bar i/2 + 1 (two notes per bar).
mg::StableId g_pitchNote = 0, g_addedNote = 0, g_removedNote = 0, g_velocityNote = 0, g_bar3Other = 0, g_unchanged = 0;

mg::Composition songB() {
    mg::Composition c = baseSong();
    c.tracks[0].notes[4].pitch += 1;  // bar 3
    g_pitchNote = c.tracks[0].notes[4].id;
    g_bar3Other = c.tracks[0].notes[5].id;
    g_unchanged = c.tracks[0].notes[0].id;
    return c;
}

mg::Composition songC() {
    mg::Composition c = baseSong();
    g_removedNote = c.tracks[0].notes[12].id;  // bar 7
    c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 12);
    mg::Note n;
    n.id = c.allocateId();
    n.start = 4 * kBar + 480;  // bar 5
    n.duration = 240;
    n.pitch = 79;
    n.velocity = 80;
    g_addedNote = n.id;
    c.tracks[0].notes.push_back(n);
    c.tracks[0].sortEvents();
    return c;
}

mg::Composition songD() {
    mg::Composition c = baseSong();
    c.tracks[0].notes[2].velocity = 70;  // bar 2
    g_velocityNote = c.tracks[0].notes[2].id;
    return c;
}

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x1789;
};

bool commitScore(WorkspaceService& svc, const std::string& branch, const mg::Composition& score) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "fixture edit";
    auto c = svc.commit(r, Actor::user());
    if (!c.ok()) std::printf("fixture commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    return c.ok();
}

std::shared_ptr<MemoryWorkspaceStore> build() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto seeded = std::make_shared<Seeded>();
    IdGenerator ids([seeded] { return seeded->ms += 7; },
                    [seeded](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            seeded->state = seeded->state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(seeded->state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [seeded] { return UtcTime{seeded->ms += 11}; };
    auto svc = WorkspaceService::create(*store, "MG-1789 song", ids, clock);
    if (!svc.ok()) return nullptr;
    if (!commitScore(svc.value(), "main", baseSong())) return nullptr;
    const std::vector<std::pair<std::string, mg::Composition>> branches = {{"b", songB()}, {"c", songC()}, {"d", songD()}};
    for (const auto& [name, score] : branches) {
        if (!svc->createBranch(name, BranchKind::Draft, "main", Actor::user()).ok()) return nullptr;
        if (!commitScore(svc.value(), name, score)) return nullptr;
    }
    return store;
}

std::shared_ptr<MemoryWorkspaceStore> g_store;

st::Host testHost() {
    st::Host h;
    h.program = "revision_note_diff_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        if (dir != "song") return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? build() : g_store;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
};

RunOut studio(const std::string& to, bool notes) {
    std::vector<std::string> args = {"studio", "branch", "diff", "--from", "main", "--to", to};
    if (notes) args.push_back("--notes");
    args.insert(args.end(), {"--project", "song", "--json"});
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
    return r;
}

std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 2000) + " " + r.err.substr(0, 300); }

// The verdict: the listed ids are exactly the expected changed notes, each once.
bool exactList(const std::vector<mg::StableId>& listed, const std::set<mg::StableId>& expected) {
    const std::set<mg::StableId> ids(listed.begin(), listed.end());
    return ids.size() == listed.size() && ids == expected;
}

std::vector<mg::StableId> listedIds(const Json& result) {
    std::vector<mg::StableId> out;
    for (const auto& e : result["notes"].asArray()) out.push_back(static_cast<mg::StableId>(e["id"].asInt()));
    return out;
}

// Bars whose F1 is below 1.0; every other bar must be exactly 1.0. Also checks the row count and numbering.
std::set<int> barsBelowOne(const Json& result, std::size_t wantRows, bool& wellFormed) {
    std::set<int> below;
    const auto& rows = result["bars"].asArray();
    wellFormed = rows.size() == wantRows;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (r["bar"].asInt() != static_cast<std::int64_t>(i + 1)) wellFormed = false;
        const double f1 = r["f1"].asDouble(-1.0);
        if (f1 < 1.0) below.insert(static_cast<int>(i + 1));
        else if (f1 != 1.0) wellFormed = false;
    }
    return below;
}

}  // namespace

MG_TEST_MAIN(revision_note_diff_check) {
    g_store = build();
    EXPECT(g_store != nullptr, "fixture built");
    if (!g_store) return 1;
    bool ok = false;

    // US1 + US2: one pitch change in bar 3.
    auto b = studio("b", true);
    EXPECT(b.code == 0, "diff main->b --notes runs" + why(b));
    const Json& rb = b.env["result"];
    EXPECT(exactList(listedIds(rb), {g_pitchNote}), "one pitch change lists exactly that note" + why(b));
    if (rb["notes"].asArray().size() == 1) {
        const Json& e = rb["notes"].asArray()[0];
        EXPECT(e["kind"].asString() == "modified" && e["fields"].asArray().size() == 1 && e["fields"].asArray()[0].asString() == "pitch",
               "kind modified, fields [pitch]" + why(b));
        EXPECT(e["bar"].asInt() == 3 && e["beat"].asInt() == 1, "bar 3 beat 1" + why(b));
        EXPECT(e["after"]["pitch"].asInt() == e["before"]["pitch"].asInt() + 1, "before and after pitch" + why(b));
    }
    EXPECT(rb["counts"]["notes_modified"].asInt() == 1 && rb["counts"]["notes_added"].asInt() == 0 &&
               rb["counts"]["notes_removed"].asInt() == 0 && rb["counts"]["notes_moved"].asInt() == 0,
           "counts 0/0/1/0 from the same comparison" + why(b));
    EXPECT(barsBelowOne(rb, 8, ok) == std::set<int>{3} && ok, "bars 1-2, 4-8 F1 1.0, bar 3 below" + why(b));
    EXPECT(rb["f1_rule"].asString() == "notes match by track, onset tick and pitch", "the F1 rule is stated" + why(b));

    // Planted lists fed to the same verdict: both rejected.
    EXPECT(!exactList({g_pitchNote, g_bar3Other}, {g_pitchNote}), "planted whole-bar-listing rejected");
    EXPECT(!exactList({g_pitchNote, g_unchanged}, {g_pitchNote}), "planted extra-note rejected");

    // One note added (bar 5) and one removed (bar 7).
    auto c = studio("c", true);
    const Json& rc = c.env["result"];
    EXPECT(c.code == 0 && exactList(listedIds(rc), {g_addedNote, g_removedNote}), "two changes list exactly two notes" + why(c));
    for (const auto& e : rc["notes"].asArray()) {
        if (static_cast<mg::StableId>(e["id"].asInt()) == g_addedNote)
            EXPECT(e["kind"].asString() == "added" && e["bar"].asInt() == 5 && e["before"].isNull(), "the added note" + why(c));
        else
            EXPECT(e["kind"].asString() == "removed" && e["bar"].asInt() == 7 && e["after"].isNull(), "the removed note" + why(c));
    }
    EXPECT(barsBelowOne(rc, 8, ok) == (std::set<int>{5, 7}) && ok, "only bars 5 and 7 below 1.0" + why(c));

    // Self-compare: nothing listed, every bar 1.0.
    auto same = studio("main", true);
    EXPECT(same.code == 0 && same.env["result"]["notes"].asArray().empty(), "self-compare lists nothing" + why(same));
    EXPECT(barsBelowOne(same.env["result"], 8, ok).empty() && ok, "self-compare: every bar 1.0" + why(same));

    // Velocity only: listed, but its bar keeps F1 1.0 (F1 matches by track, onset and pitch).
    auto d = studio("d", true);
    const Json& rd = d.env["result"];
    EXPECT(d.code == 0 && exactList(listedIds(rd), {g_velocityNote}), "velocity change lists one note" + why(d));
    if (rd["notes"].asArray().size() == 1)
        EXPECT(rd["notes"].asArray()[0]["fields"].asArray().size() == 1 &&
                   rd["notes"].asArray()[0]["fields"].asArray()[0].asString() == "velocity",
               "fields [velocity]" + why(d));
    EXPECT(barsBelowOne(rd, 8, ok).empty() && ok, "velocity change: every bar 1.0" + why(d));

    // Without --notes: exactly the earlier keys, and the same values as the --notes result holds for them.
    auto plain = studio("b", false);
    EXPECT(plain.code == 0, "diff without --notes runs" + why(plain));
    const std::vector<std::string> keys = {"counts", "empty", "from", "from_hash", "summary", "to", "to_hash"};
    std::vector<std::string> got;
    for (const auto& [k, v] : plain.env["result"].asObject()) got.push_back(k);
    EXPECT(got == keys, "without --notes the result has exactly today's keys" + why(plain));
    Json rebuilt = Json::object();
    for (const auto& k : keys) rebuilt[k] = rb[k];
    EXPECT(rebuilt.dump() == plain.env["result"].dump(), "without --notes the result equals today's fields" + why(plain));

    // Unknown revision: refused as today.
    auto unknown = studio("no-such-branch", true);
    EXPECT(unknown.code != 0 && (unknown.out + unknown.err).find("ws.diff.unknown") != std::string::npos, "unknown revision refused" + why(unknown));

    // Clarification 2026-12-23 (reader aa4d): --from is the older side; bars are counted on the --to time map, and when the
    // --from song is longer its extra bars are listed too, counted on its own time map and compared against no notes.
    // --to: the notes before tick 2880 (0, 960, 1920; each 960 long) in 3/4, so it ends at tick 2880 = 2 bars of 3/4;
    // --from: 8 bars of 4/4. The --from notes from tick 2880 on lie in --from's own bars 2 (its second half) to 8.
    {
        mg::Composition older = baseSong();
        mg::Composition newer = baseSong();
        newer.timeMap.setMeter(0, 3, 4);
        auto& tn = newer.tracks[0].notes;
        tn.erase(std::remove_if(tn.begin(), tn.end(), [](const mg::Note& n) { return n.start >= 2 * 1440; }), tn.end());
        const auto rows = barMatches(older, newer);
        // Rows: the 2 bars of --to, then one row per own bar of --from from the bar holding tick 2880 (its bar 2) to its
        // bar 8: 2 + 7 = 9 rows. Counted on the --to map instead, the last --from note (tick 14400) would give 11 rows.
        EXPECT(rows.size() == 9, "a longer --from song: its extra bars are listed (9 rows, got " + std::to_string(rows.size()) + ")");
        std::size_t extraFrom = 0, extraTo = 0;
        for (std::size_t i = 2; i < rows.size(); ++i) {
            extraFrom += rows[i].fromNotes;
            extraTo += rows[i].toNotes;
        }
        EXPECT(extraTo == 0, "the extra bars compare against no notes");
        EXPECT(rows.size() == 9 && rows[8].fromNotes == 2 && rows[8].f1 == 0.0, "the last extra row is --from's own bar 8 (2 notes, F1 0)");
        (void)extraFrom;
    }

    if (g_failures) return 1;
    std::printf("revision_note_diff_check: OK\n");
    return 0;
}
