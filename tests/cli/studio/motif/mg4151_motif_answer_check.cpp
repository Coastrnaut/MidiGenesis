// MG-4151 core.mg4151.motif_answer: `studio motif answer` (the studio command family of the command line, on in-memory song
// workspaces) stores the answer of chosen bars as a proposal that waits for approval and prints the relation report with
// the warning for notes that leave the key; empty source bars and locked answer bars are refused with the reason
// (specs/4151-*).
// Fixture: a song in C major whose Lead plays C4 F4 B4 in bar 1 (one rest bar after it). The answer of bar 1, five
// semitones up at bar 3, is F4 A#4 E5; A#4 is outside C major.
// Planted faults, each caught here: no caller (the command not registered: unknown command), the lock check left out (the
// locked cases store a proposal).
// Offline: no provider, no network. Prints "mg4151_motif_answer_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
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

enum class Variant { Plain, LockedNote, RegionLock, LockedPart, LockedSection };
constexpr mg::Tick kBar = 1920;

mg::Composition song(Variant v) {
    mg::Composition c;
    mg::Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    s.locked = v == Variant::LockedSection;  // covers the answer bar 3
    c.sections.push_back(s);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    const int pitches[] = {60, 65, 71};
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = static_cast<mg::Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pitches[i];
        n.velocity = 90;
        t.notes.push_back(n);
    }
    if (v == Variant::LockedNote) {  // a locked note in bar 3
        mg::Note n;
        n.id = c.allocateId();
        n.start = 2 * kBar + 960;
        n.duration = 240;
        n.pitch = 67;
        n.velocity = 80;
        n.locked = true;
        t.notes.push_back(n);
    }
    if (v == Variant::LockedPart) t.locked = true;
    c.tracks.push_back(t);
    if (v == Variant::RegionLock) {
        mg::RegionLock l;
        l.id = "rl1";
        l.start = 2 * kBar;
        l.end = 3 * kBar;
        l.tracks = {c.tracks[0].id};
        l.kinds = mg::kRegionNotes;
        l.reason = "approved answer bar";
        if (!mg::setRegionLocks(c, {l}).ok()) std::printf("fixture region lock refused\n");
    }
    return c;
}

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x4151;
};

bool commitScore(WorkspaceService& svc, const mg::Composition& score, ChangeKind kind = ChangeKind::ManualEdit) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = kind;
    r.reason = kind == ChangeKind::LockChange ? "fixture lock" : "fixture edit";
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
    auto svc = WorkspaceService::create(*store, "MG-4151 song", ids, clock);
    if (!svc.ok()) return nullptr;
    // Locks are a lock change of their own (ws.service.locked otherwise): the song without its locks first, then the locks.
    mg::Composition open = song(v);
    for (auto& sec : open.sections) sec.locked = false;
    for (auto& t : open.tracks) {
        t.locked = false;
        for (auto& n : t.notes) n.locked = false;
    }
    if (v == Variant::RegionLock && !mg::setRegionLocks(open, {}).ok()) return nullptr;
    if (!commitScore(svc.value(), open)) return nullptr;
    if (v != Variant::Plain && !commitScore(svc.value(), song(v), ChangeKind::LockChange)) return nullptr;
    return store;
}

std::map<std::string, Variant> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "mg4151_motif_answer_check";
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

RunOut studio(std::vector<std::string> words, const std::string& project) {
    std::vector<std::string> args = {"studio"};
    for (auto& w : words) args.push_back(w);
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

std::string head(const std::string& project) { return studio({"info"}, project).env["result"]["head"]["revision"].asString(); }
std::string lead(const std::string& project) { return std::to_string(song(g_kinds[project]).tracks[0].id); }  // the fixture's ids are fixed
std::int64_t proposals(const std::string& project) { return studio({"proposals", "list"}, project).env["result"]["count"].asInt(-1); }

RunOut answer(const std::string& project, const char* startBar, const char* endBar, bool dryRun = false) {
    std::vector<std::string> words = {"motif", "answer", "--track", lead(project), "--start-bar", startBar, "--end-bar", endBar, "--at-bar", "2", "--semitones", "5"};
    if (dryRun) words.push_back("--dry-run");
    else words.insert(words.end(), {"--base-revision", head(project)});
    return studio(words, project);
}

}  // namespace

MG_TEST_MAIN(mg4151_motif_answer_check) {
    for (auto [name, v] : std::map<std::string, Variant>{{"plain", Variant::Plain}, {"locknote", Variant::LockedNote}, {"region", Variant::RegionLock}, {"lockedpart", Variant::LockedPart}, {"lockedsection", Variant::LockedSection}}) {
        g_kinds[name] = v;
        g_stores[name] = build(v);
        EXPECT(g_stores[name], "fixture " + name + " built");
        if (!g_stores[name]) return 1;
    }

    // AC-1: the answer is stored as a waiting proposal; main does not change; the report and the warning are printed.
    const std::string before = head("plain");
    EXPECT(!before.empty(), "studio info gives the head");
    auto dry = answer("plain", "0", "1", true);
    EXPECT(dry.code == 0, "dry run answers" + why(dry));
    EXPECT(!dry.env["result"]["proposal"].isObject(), "a dry run stores no proposal" + why(dry));
    EXPECT(proposals("plain") == 0, "no proposal after the dry run");
    auto made = answer("plain", "0", "1");
    EXPECT(made.code == 0, "motif answer runs" + why(made));
    const Json& res = made.env["result"];
    EXPECT(res["proposal"]["candidate_branch"].isString(), "the answer is stored as a candidate" + why(made));
    EXPECT(proposals("plain") == 1, "studio proposals lists one waiting proposal");
    EXPECT(head("plain") == before, "main is unchanged");
    EXPECT(res["relation"].asString() == "real +5", "relation real +5" + why(made));
    EXPECT(res["notes"].asInt() == 3, "three answer notes" + why(made));
    const std::string report = res["report"].asString();
    EXPECT(report.rfind("relation: real +5\n", 0) == 0, "the report starts with the relation: " + report);
    EXPECT(report.find("0 480 60 -> 3840 480 65 interval 5 offset 3840 holds") != std::string::npos, "the first pair: " + report);
    EXPECT(report.find("960 480 71 -> 4800 480 76") != std::string::npos, "the third pair: " + report);
    EXPECT(report.find("warning: ") != std::string::npos && report.find("outside C major") != std::string::npos, "the report warns: " + report);
    const Json& warnings = made.env["warnings"];
    EXPECT(warnings.size() == 1 && warnings.asArray()[0].asString().find("1 note out of the key") != std::string::npos &&
               warnings.asArray()[0].asString().find("outside C major") != std::string::npos,
           "one warning names the note that left C major" + why(made));

    // AC-3: empty source bars and locked answer bars are refused with the reason; nothing is stored.
    auto empty = answer("plain", "1", "2");
    EXPECT(empty.code != 0 && empty.out.find("studio.validation.motif") != std::string::npos && empty.out.find("no note of part 'Lead' starts in bar 2") != std::string::npos,
           "empty source bars refused naming bars and part" + why(empty));
    EXPECT(proposals("plain") == 1, "no proposal from the refused empty request");
    struct Case { const char* project; const char* reason; };
    for (const Case& k : {Case{"locknote", "part 'Lead' has a locked note in bar 3"}, Case{"region", "region lock rl1 covers part 'Lead' in bar 3 (reason: approved answer bar)"}, Case{"lockedpart", "part 'Lead' is locked"}, Case{"lockedsection", "the locked section verse covers bar 3"}}) {
        auto r = answer(k.project, "0", "1");
        EXPECT(r.code != 0 && r.out.find("ws.service.locked") != std::string::npos && r.out.find(k.reason) != std::string::npos,
               std::string(k.project) + " refused naming the lock" + why(r));
        EXPECT(proposals(k.project) == 0, std::string(k.project) + ": no proposal stored");
    }
    // Answer bars overlapping the source bars are refused.
    auto overlap = studio({"motif", "answer", "--track", lead("plain"), "--start-bar", "0", "--end-bar", "3", "--at-bar", "2", "--semitones", "5", "--dry-run"}, "plain");
    EXPECT(overlap.code != 0 && overlap.out.find("would overlap the source (bars 1-3)") != std::string::npos, "overlap refused" + why(overlap));

    if (g_failures == 0) std::printf("mg4151_motif_answer_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
