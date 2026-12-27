// MG-4161 core.mg4161.branch_diff: `studio branch diff` and `studio branch merge --dry-run` (the studio command family of the
// command line, on in-memory song workspaces) count right and agree (specs/4161-*).
// Fixture: main has 8 notes, one chord, two sections and the pad and bass guard on; the draft `idea`, forked from it, gives
// note 3 a new number (same content), note 5 a new number and a new pitch, note 7 a release velocity of 90, the chord a new
// root, the second section a new energy, and removes the guard. main does not change after the fork.
// Planted faults, each caught here: comparison by number only (notes_removed 2), no release_velocity field (modified 0), no
// setting compare (song empty). The whole-song taking and outside-scope naming of chords and sections come from MG-4159
// (src/workspace/selective_merge.cpp, merged in); checked here as the agreement of diff and merge.
// Offline: no provider, no network. Prints "mg4161_branch_diff_check: OK".
#include "mg_test_main.h"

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

enum class Variant { Full, ReleaseAs64 };

mg::Composition baseSong() {
    mg::Composition c;
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    mg::ChordEvent ch;
    ch.start = 0;
    ch.duration = 1920 * 8;
    ch.symbol = "C";
    ch.roman = "I";
    ch.root = 0;
    ch.pitchClasses = {0, 4, 7};
    c.chords.push_back(ch);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 8; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    c.metadata["pad_bass_guard"] = "on";
    return c;
}

// Gives note `index` of the Lead a new number (and optionally a new pitch).
void renumber(mg::Composition& c, std::size_t index, int pitchDelta) {
    mg::Note n = c.tracks[0].notes[index];
    n.id = c.allocateId();
    n.pitch += pitchDelta;
    c.tracks[0].notes[index] = n;
    c.tracks[0].sortEvents();
}

mg::Composition ideaSong(Variant v) {
    mg::Composition c = baseSong();
    if (v == Variant::ReleaseAs64) {
        c.tracks[0].notes[7].releaseVelocity = 64;  // 0 is written as 64: no change
        return c;
    }
    renumber(c, 3, 0);
    renumber(c, 5, 2);
    for (auto& n : c.tracks[0].notes)
        if (n.start == 7 * 1920) n.releaseVelocity = 90;
    c.chords[0].root = 5;
    c.chords[0].symbol = "F";
    c.chords[0].roman = "IV";
    c.chords[0].pitchClasses = {5, 9, 0};
    c.sections[1].energy = 0.9;
    c.metadata.erase("pad_bass_guard");
    return c;
}

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x4161;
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

std::shared_ptr<MemoryWorkspaceStore> build(Variant v) {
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
    auto svc = WorkspaceService::create(*store, "MG-4161 song", ids, clock);
    if (!svc.ok()) return nullptr;
    if (!commitScore(svc.value(), "main", baseSong())) return nullptr;
    if (!svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok()) return nullptr;
    if (!commitScore(svc.value(), "idea", ideaSong(v))) return nullptr;
    return store;
}

std::map<std::string, Variant> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "mg4161_branch_diff_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_kinds.find(dir);
        if (k == g_kinds.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? build(k->second) : g_stores[dir];  // a dry run works on a copy
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
};

RunOut studio(std::vector<std::string> words, const std::string& project, std::vector<std::string> opts) {
    std::vector<std::string> args = {"studio"};
    for (auto& w : words) args.push_back(w);
    for (auto& o : opts) args.push_back(o);
    args.insert(args.end(), {"--project", project, "--json"});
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

std::int64_t count(const RunOut& r, const char* key) { return r.env["result"]["counts"][key].asInt(); }

}  // namespace

MG_TEST_MAIN(mg4161_branch_diff_check) {
    g_kinds["song"] = Variant::Full;
    g_stores["song"] = build(Variant::Full);
    g_kinds["same64"] = Variant::ReleaseAs64;
    g_stores["same64"] = build(Variant::ReleaseAs64);
    EXPECT(g_stores["song"] && g_stores["same64"], "fixtures built");
    if (!g_stores["song"] || !g_stores["same64"]) return 1;

    // AC-1 and AC-2: the diff from main to idea.
    auto diff = studio({"branch", "diff"}, "song", {"--from", "main", "--to", "idea"});
    EXPECT(diff.code == 0, "branch diff runs" + why(diff));
    EXPECT(count(diff, "notes_renumbered") == 1, "one renumbered note of equal content" + why(diff));
    EXPECT(count(diff, "notes_removed") == 1 && count(diff, "notes_added") == 1, "the repitched renumbered note stays removed and added" + why(diff));
    EXPECT(count(diff, "notes_modified") == 1, "the release velocity change is one changed note" + why(diff));
    EXPECT(count(diff, "notes_moved") == 0, "nothing moved" + why(diff));
    EXPECT(count(diff, "chords") == 1 && count(diff, "sections") == 1, "one chord and one section" + why(diff));
    EXPECT(count(diff, "song") == 1, "one song setting" + why(diff));
    EXPECT(diff.env["result"]["summary"].asString().find("Renumbered: 1.") != std::string::npos, "the summary names the renumbered note" + why(diff));
    {
        auto svc = WorkspaceService::open(*g_stores["song"]);
        auto d = diffVersions(svc.value(), "main", "idea");
        EXPECT(d.ok(), "version diff");
        if (d.ok()) {
            bool release = false;
            for (const auto& n : d->notes)
                if (n.kind == DiffKind::Modified)
                    for (const auto& f : n.fields) release = release || f == "release_velocity";
            EXPECT(release, "the changed note names release_velocity");
            EXPECT(d->song.size() == 1 && d->song[0] == "setting:pad_bass_guard", "the setting is named");
            EXPECT(d->renumbered.size() == 1 && d->renumbered[0].first != d->renumbered[0].second, "renumbered pair listed");
        }
    }
    // 0 and 64 are the same release velocity: nothing changed.
    auto same = studio({"branch", "diff"}, "same64", {"--from", "main", "--to", "idea"});
    EXPECT(same.code == 0 && same.env["result"]["empty"].asBool(), "release velocity 0 -> 64 is no change" + why(same));
    auto ident = studio({"branch", "diff"}, "song", {"--from", "main", "--to", "main"});
    EXPECT(ident.code == 0 && ident.env["result"]["empty"].asBool(), "identical versions: empty diff" + why(ident));

    // AC-3: a whole-song merge of idea into the unchanged main takes or names every counted change. The changed chord
    // leaves notes off it, a musical clash (MG-745), so the merges accept it: the check is about what is taken.
    auto merge = studio({"branch", "merge"}, "song", {"--branch", "main", "--from", "idea", "--accept-semantic", "--dry-run"});
    EXPECT(merge.code == 0, "merge dry run runs" + why(merge));
    std::set<std::string> taken, leftOut;
    std::size_t noteItems = 0;
    for (const auto& t : merge.env["result"]["taken"].asArray()) {
        taken.insert(t.asString());
        if (t.asString().rfind("note:", 0) == 0) ++noteItems;
    }
    for (const auto& l : merge.env["result"]["left_out"].asArray())
        leftOut.insert(l["part"].asString() + "=" + l["reason"].asString());
    const std::int64_t want = count(diff, "notes_added") + count(diff, "notes_removed") + count(diff, "notes_modified") +
                              count(diff, "notes_moved") + 2 * count(diff, "notes_renumbered");
    EXPECT(static_cast<std::int64_t>(noteItems) == want, "note items taken = added + removed + changed + moved + 2 x renumbered" + why(merge));
    EXPECT(taken.count("setting:pad_bass_guard") == 1, "the setting is taken" + why(merge));
    EXPECT(taken.count("chord:0") == 1, "the whole-song merge takes the chord (MG-4159)" + why(merge));
    EXPECT(taken.count("section:4") == 1, "the whole-song merge takes the section (MG-4159)" + why(merge));
    std::size_t chordsAndSections = 0;
    for (const auto& t : taken) chordsAndSections += t.rfind("chord:", 0) == 0 || t.rfind("section:", 0) == 0;
    for (const auto& l : leftOut) chordsAndSections += l.rfind("chord:", 0) == 0 || l.rfind("section:", 0) == 0;
    EXPECT(static_cast<std::int64_t>(chordsAndSections) == count(diff, "chords") + count(diff, "sections"),
           "each counted chord and section is taken or left out" + why(merge));

    // A bar-range merge over the whole song takes the chord and the section (as before).
    auto bars = studio({"branch", "merge"}, "song", {"--branch", "main", "--from", "idea", "--bars", "1-8", "--accept-semantic", "--dry-run"});
    std::set<std::string> barsTaken;
    for (const auto& t : bars.env["result"]["taken"].asArray()) barsTaken.insert(t.asString());
    EXPECT(bars.code == 0 && barsTaken.count("chord:0") == 1 && barsTaken.count("section:4") == 1, "bar-range merge takes chord and section" + why(bars));
    // A merge of bars 1-4 takes the chord that starts there and names the section of bar 5 as left out.
    auto half = studio({"branch", "merge"}, "song", {"--branch", "main", "--from", "idea", "--bars", "1-4", "--accept-semantic", "--dry-run"});
    std::set<std::string> halfTaken, halfLeft;
    for (const auto& t : half.env["result"]["taken"].asArray()) halfTaken.insert(t.asString());
    for (const auto& l : half.env["result"]["left_out"].asArray()) halfLeft.insert(l["part"].asString() + "=" + l["reason"].asString());
    EXPECT(half.code == 0 && halfTaken.count("chord:0") == 1 && halfLeft.count("section:4=outside_scope") == 1,
           "bars 1-4: chord taken, section named as left out" + why(half));

    if (g_failures) {
        std::printf("mg4161_branch_diff_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("mg4161_branch_diff_check: OK\n");
    return 0;
}
