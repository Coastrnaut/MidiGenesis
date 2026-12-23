// MG-4150: `studio role run` on a draft names what it read. On the user's way: the studio command line with the
// in-process mock provider only (labelled mock, never a real model), 0 outbound connections, 0 USD. Song kinds: a song
// with branches in a project (main and the draft alt-1, which holds one more track, DraftLead) and a song opened with
// --input (main only).
//   role_draft_check draft   <scratch> <fixture>   cli.studio.role_draft_draft    AC-1: --branch alt-1 reads the draft
//   role_draft_check read    <scratch> <fixture>   cli.studio.role_draft_read     AC-2: the answer names branch and version
//   role_draft_check unknown <scratch> <fixture>   cli.studio.role_draft_unknown  AC-3: unknown branch refused first
//   role_draft_check note    <scratch> <fixture>   cli.studio.role_draft_note     AC-4: proposing is not possible, said first
// <fixture> holds one.mgl (tests/fixtures/album_stage/planted). Each mode also feeds its checker one planted fault and
// expects it rejected. Prints "role_draft_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}

const std::string kNoteStart = "proposing is not possible on a draft: proposals are made against main's head, so this run on '";

// ---------------- song and mock scripts ----------------
mg::Composition song(bool withLead) {
    mg::Composition c;
    c.title = "Role draft check";
    auto addTrack = [&c](const std::string& name, mg::TrackRole role, int base, int count) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (int i = 0; i < count; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = base + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    };
    addTrack("Bass", mg::TrackRole::Bass, 40, 4);
    if (withLead) addTrack("DraftLead", mg::TrackRole::Lead, 72, 6);
    return c;
}

Json call(const std::string& id, const std::string& name) {
    Json c = Json::object();
    c["id"] = id;
    c["name"] = name;
    c["input"] = Json::object();
    return c;
}
Json toolReply(std::vector<Json> calls) {
    Json r = Json::object();
    r["text"] = "";
    r["stop_reason"] = "tool_use";
    Json a = Json::array();
    for (auto& c : calls) a.push(std::move(c));
    r["tool_calls"] = a;
    return r;
}
Json endReply(const std::string& text) {
    Json r = Json::object();
    r["text"] = text;
    r["stop_reason"] = "end_turn";
    return r;
}
fs::path mockScript(const fs::path& file, std::vector<Json> replies) {
    Json rs = Json::array();
    for (auto& r : replies) rs.push(std::move(r));
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = rs;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = "role-draft-check";
    d["replies"] = authored;
    writeFile(file, d.dump());
    return file;
}
// The summary and the read tool, then an end: two song-reading tool calls.
fs::path readingScript(const fs::path& dir) {
    return mockScript(dir / "reading.mock.json", {toolReply({call("call_1", "song_summary"), call("call_2", "song_read")}), endReply("read")});
}

// ---------------- in-process host ----------------
struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 700) + " " + r.err.substr(0, 300); }

struct Project {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    bool ok = false;
    Project() {
        auto svc = ws::WorkspaceService::create(*store, "Role draft check");
        if (!svc.ok()) return;
        if (!commit(svc.value(), "main", song(false))) return;
        if (!svc.value().createBranch("alt-1", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok()) return;
        if (!commit(svc.value(), "alt-1", song(true))) return;
        auto s = store;
        host.program = "role_draft_check";
        host.openProject = [s](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
            if (dir != "p") return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
        ok = true;
    }
    static bool commit(ws::WorkspaceService& svc, const std::string& branch, mg::Composition c) {
        auto head = svc.snapshot(branch);
        if (!head.ok()) return false;
        ws::ChangeRequest req{branch, head.value().token.str(), ws::envelopeFromScore(std::move(c)).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        return svc.commit(req, ws::Actor::user()).ok();
    }
    std::string head(const std::string& branch) {
        auto svc = ws::WorkspaceService::open(*store);
        return svc.ok() ? svc.value().snapshot(branch).value().revision.id.str() : std::string();
    }
    std::size_t proposalCount() {
        const RunOut r = run({"studio", "proposals", "list", "--project", "p"});
        return r.result()["proposals"].isArray() ? r.result()["proposals"].size() : 0;
    }
    RunOut run(std::vector<std::string> args) {
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        args.push_back("--json");
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        r.err = err.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
    RunOut role(const std::string& role, const fs::path& script, std::vector<std::string> extra) {
        std::vector<std::string> a{"studio", "role", "run", role, "--task", "look at the song", "--provider", "mock:" + script.generic_string(),
                                   "--project", "p"};
        a.insert(a.end(), extra.begin(), extra.end());
        return run(a);
    }
};

// The executed tool events of an --events run (standard error, one JSON line each).
std::vector<Json> toolEvents(const RunOut& r) {
    std::vector<Json> events;
    std::istringstream lines(r.err);
    std::string line;
    while (std::getline(lines, line)) {
        auto j = Json::parse(line);
        if (j.ok() && j.value()["event"].asString() == "tool_loop" && j.value()["executed"].asBool(false)) events.push_back(j.value());
    }
    return events;
}

// ---------------- checkers (each also fed a planted fault) ----------------
// AC-1: both song-reading tool events name the draft and its head.
bool readsDraft(const std::vector<Json>& events, const std::string& draftHead) {
    if (events.size() < 2) return false;
    for (const auto& e : events)
        if (e["read_from"]["branch"].asString() != "alt-1" || e["read_from"]["revision"].asString() != draftHead) return false;
    return true;
}
// AC-2: the answer names the branch read and that branch's head.
bool namesRead(const Json& result, const std::string& branch, const std::string& head) {
    return result["read"]["branch"].asString() == branch && result["read"]["revision"].asString() == head && !head.empty();
}
// AC-3: refused as a usage error before any provider call; nothing staged.
bool refusedFirst(const RunOut& r) {
    const Json& calls = r.result()["provider_calls"];
    return r.code == 2 && r.errCode() == "studio.usage.role_branch" && (!calls.isInt() || calls.asInt() == 0);
}
// AC-4: the note is in the answer (also of a dry run) and nothing was sent.
bool notesFirst(const RunOut& r, const std::string& branch) {
    const std::string want = kNoteStart + branch + "' can stage none";
    return r.code == 0 && r.result()["draft_note"].asString() == want && r.result()["provider_calls"].asInt() == 0;
}
bool warns(const RunOut& r, const std::string& text) {
    if (!r.env["warnings"].isArray()) return false;
    for (const auto& w : r.env["warnings"].asArray())
        if (w.isString() && w.asString() == text) return true;
    return false;
}

// A role that proposes (or not) and still offers tools on the draft (dry run exits 0).
std::string pickRole(Project& p, const fs::path& script, bool proposes) {
    std::vector<std::string> ids;
    if (proposes) ids.push_back("bass_specialist");
    for (const auto& prof : mg::orch::builtinRoleProfiles())
        if (prof.proposesChanges == proposes) ids.push_back(prof.id);
    for (const auto& id : ids) {
        const auto* prof = mg::orch::findRoleProfile(id);
        if (!prof || prof->proposesChanges != proposes) continue;
        if (p.role(id, script, {"--branch", "alt-1", "--dry-run"}).code == 0) return id;
    }
    return {};
}

int modeDraft(const fs::path& dir) {
    Project p;
    EXPECT(p.ok, "the planted project");
    const auto script = readingScript(dir);
    const std::string draftHead = p.head("alt-1"), mainHead = p.head("main");
    const RunOut draft = p.role("lead_composer", script, {"--branch", "alt-1", "--events"});
    EXPECT(draft.code == 0, "draft run: " + describe(draft));
    EXPECT(readsDraft(toolEvents(draft), draftHead), "both tool events read alt-1 at its head: " + draft.err.substr(0, 600));
    EXPECT(p.head("main") == mainHead && draft.result()["main_unchanged"].asBool(), "main unchanged");
    // Planted fault: the binding dropped (the same run without --branch reads main); the checker must reject it.
    const RunOut dropped = p.role("lead_composer", script, {"--events"});
    EXPECT(dropped.code == 0, "main run: " + describe(dropped));
    EXPECT(!readsDraft(toolEvents(dropped), draftHead), "planted: the events of a run without the binding are rejected");
    if (g_failures) return 1;
    std::printf("role_draft_check: OK draft\n");
    return 0;
}

int modeRead(const fs::path& dir) {
    Project p;
    EXPECT(p.ok, "the planted project");
    const auto script = readingScript(dir);
    const std::string draftHead = p.head("alt-1"), mainHead = p.head("main");
    const RunOut onMain = p.role("lead_composer", script, {});
    EXPECT(onMain.code == 0 && namesRead(onMain.result(), "main", mainHead), "main run names main and its head: " + describe(onMain));
    EXPECT(onMain.result()["main_head"].asString() == mainHead && onMain.result()["main_unchanged"].asBool(), "main fields as before");
    EXPECT(!onMain.result().contains("draft_note"), "no draft note on main");
    const RunOut onDraft = p.role("lead_composer", script, {"--branch", "alt-1"});
    EXPECT(onDraft.code == 0 && namesRead(onDraft.result(), "alt-1", draftHead), "draft run names alt-1 and its head: " + describe(onDraft));
    EXPECT(onDraft.result()["main_head"].asString() == mainHead, "main_head stays main's head");
    const RunOut dry = p.role("lead_composer", script, {"--branch", "alt-1", "--dry-run"});
    EXPECT(dry.code == 0 && namesRead(dry.result(), "alt-1", draftHead) && dry.result()["provider_calls"].asInt() == 0,
           "dry run names alt-1 and sends nothing: " + describe(dry));
    const RunOut mainBranch = p.role("lead_composer", script, {"--branch", "main", "--dry-run"});
    EXPECT(mainBranch.code == 0 && namesRead(mainBranch.result(), "main", mainHead) && !mainBranch.result().contains("draft_note"),
           "--branch main is main: " + describe(mainBranch));
    // Planted fault: an answer without `read`.
    Json erased = onDraft.result();
    erased.mutObject().erase("read");
    EXPECT(!namesRead(erased, "alt-1", draftHead), "planted: an answer without read is rejected");
    if (g_failures) return 1;
    std::printf("role_draft_check: OK read\n");
    return 0;
}

int modeUnknown(const fs::path& dir, const fs::path& fixture) {
    Project p;
    EXPECT(p.ok, "the planted project");
    const auto script = readingScript(dir);
    const std::string mainHead = p.head("main");
    const std::size_t before = p.proposalCount();
    const RunOut r = p.role("lead_composer", script, {"--branch", "nowhere"});
    EXPECT(refusedFirst(r), "unknown branch: exit 2 studio.usage.role_branch, no provider call: " + describe(r));
    EXPECT(r.out.find("nothing was sent or staged") != std::string::npos, "the refusal says nothing was sent");
    EXPECT(p.proposalCount() == before && p.head("main") == mainHead, "nothing staged, main unchanged");
    const RunOut proposer = p.role("bass_specialist", script, {"--branch", "nowhere", "--dry-run"});
    EXPECT(refusedFirst(proposer), "also for a proposing role and a dry run: " + describe(proposer));
    // A song opened with --input has only main.
    const RunOut input = p.run({"studio", "role", "run", "lead_composer", "--task", "look", "--provider", "mock:" + script.generic_string(), "--input",
                                (fixture / "one.mgl").generic_string(), "--branch", "alt-1"});
    EXPECT(refusedFirst(input), "--input song with --branch alt-1 is refused the same way: " + describe(input));
    // Planted fault: a refusal answer given after a provider call.
    const RunOut sent = p.role("lead_composer", script, {});
    RunOut late = r;
    late.env["result"] = sent.result();
    EXPECT(sent.result()["provider_calls"].asInt() >= 1, "the real run called the provider");
    EXPECT(!refusedFirst(late), "planted: a refusal after a provider call is rejected");
    if (g_failures) return 1;
    std::printf("role_draft_check: OK unknown\n");
    return 0;
}

int modeNote(const fs::path& dir) {
    Project p;
    EXPECT(p.ok, "the planted project");
    const auto script = mockScript(dir / "end.mock.json", {endReply("nothing to change")});
    const std::string proposer = pickRole(p, script, true), reader = pickRole(p, script, false);
    EXPECT(!proposer.empty() && !reader.empty(), "a proposing and a reviewing role run on the draft");
    const RunOut dry = p.role(proposer, script, {"--branch", "alt-1", "--dry-run"});
    EXPECT(notesFirst(dry, "alt-1"), proposer + " dry run on alt-1 says proposing is not possible: " + describe(dry));
    const std::string note = dry.result()["draft_note"].asString();
    EXPECT(warns(dry, note), "the dry run warns too");
    const std::size_t before = p.proposalCount();
    const RunOut real = p.role(proposer, script, {"--branch", "alt-1"});
    EXPECT(real.code == 0 && real.result()["draft_note"].asString() == note && warns(real, note), "the real run carries the note: " + describe(real));
    EXPECT(real.result()["proposals"].size() == 0 && p.proposalCount() == before, "nothing staged on the draft");
    const RunOut onMain = p.role(proposer, script, {"--dry-run"});
    EXPECT(onMain.code == 0 && !onMain.result().contains("draft_note"), "no note on main: " + describe(onMain));
    const RunOut reviewer = p.role(reader, script, {"--branch", "alt-1", "--dry-run"});
    EXPECT(reviewer.code == 0 && !reviewer.result().contains("draft_note"), reader + " (no proposals) has no note: " + describe(reviewer));
    // Planted fault: a dry run without the note.
    RunOut silent = dry;
    silent.env["result"].mutObject().erase("draft_note");
    EXPECT(!notesFirst(silent, "alt-1"), "planted: a dry run without the note is rejected");
    if (g_failures) return 1;
    std::printf("role_draft_check: OK note\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(role_draft_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if (argc == 4 && (mode == "draft" || mode == "read" || mode == "unknown" || mode == "note")) {
            const fs::path dir = fs::path(argv[2]) / mode;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            if (mode == "draft") return modeDraft(dir);
            if (mode == "read") return modeRead(dir);
            if (mode == "unknown") return modeUnknown(dir, argv[3]);
            return modeNote(dir);
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: role_draft_check draft|read|unknown|note <scratch> <fixture>\n");
    return 2;
}
