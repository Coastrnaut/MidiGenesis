// What a tool call over MCP answers when it finishes late, with the real McpServer and real tool calls (Qt-free, no network).
//   mcp_late_answer_check late      MG-4285: a late answer names what was stored, or nothing was stored
//   mcp_late_answer_check merge     MG-4285: song.merge stored a version and its answer is lost: the reply names the version
//   mcp_late_answer_check lost      MG-4285: the same for candidates, session songs, drafts and a closed session
//   mcp_late_answer_check patch     MG-4285: a patch that chart.patch kept is named, also when the tool itself says "refused"
//   mcp_late_answer_check approval  MG-4283: what edit.apply tells a person about keeping the music is true
//   mcp_late_answer_check storage   MG-4283: full storage names what can be done, and that works
#include "mg_test_main.h"
#include "mcp_fuzz.h"
#include "mcp_workspace_fixture.h"

#include <chrono>
#include <cstdio>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>

#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using std::chrono::milliseconds;

struct Answer {
    bool refused = false;
    std::string text;
    Json result;
};

bool startsWith(const std::string& s, const std::string& head) { return s.rfind(head, 0) == 0; }
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

// What the server works on: the sessions of midigenesis_mcp, or the one song of midigenesis_ws_mcp --grant-propose --grant-merge main.
struct Host {
    mcp::WorkspaceSessions* sessions = nullptr;
    ws::WorkspaceService* song = nullptr;
    Host(mcp::WorkspaceSessions* s) : sessions(s) {}
    Host(ws::WorkspaceService* s) : song(s) {}
};

// One tool call to a server with this time limit. Every call has its own server; what is stored stays in `host`.
Answer callTool(Host host, const mcp::ToolRegistry& tools, milliseconds limit, const std::string& tool, const Json& arguments) {
    mcp::ServerOptions o;
    o.workspace = host.sessions;
    o.songWorkspace = host.song;
    o.toolBudget = limit;
    for (const char* grant : {"candidate.write", "export.render"})
        if (!o.permissions.grantFromLaunch(grant).ok()) throw std::runtime_error("grant refused");
    if (host.song) {
        if (!o.permissions.grant("project.mutate").ok()) throw std::runtime_error("grant refused");
        o.songMergeTarget = std::string("main");
    }
    mcp::McpServer server(tools, std::move(o));
    const auto reply = server.handle(mgtest::toolCallRequest(1, tool, arguments));
    if (!reply) throw std::runtime_error("no answer from " + tool);
    const Json& r = (*reply)["result"];
    Answer a;
    a.refused = r["isError"].asBool(true);
    if (r["content"].isArray() && !r["content"].asArray().empty()) a.text = r["content"].asArray()[0]["text"].asString();
    a.result = r["structuredContent"];
    return a;
}

const milliseconds kPlenty{120000};

// The ids that candidate.list shows.
std::set<std::string> candidates(mgtest::McpWorkspaceFixture& f, const std::string& session) {
    const auto a = callTool(f.ws(), f.registry(), kPlenty, "candidate.list", mgtest::args({{"session_id", Json(session)}}));
    if (a.refused) throw std::runtime_error("candidate.list: " + a.text);
    std::set<std::string> ids;
    for (const auto& c : a.result["candidates"].asArray()) ids.insert(c["candidate_id"].asString());
    return ids;
}

Json songOf(const mgtest::McpWorkspaceFixture::Opened& o) { return mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json withPatch(const mgtest::McpWorkspaceFixture::Opened& o, const char* track) {
    Json a = songOf(o);
    a["patch"] = Json(R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"adjust_track","track":")" + track + R"(","transpose":2}]})");
    return a;
}

// A copy of a real tool that ends only after its time limit.
void addSlow(mcp::ToolRegistry& tools, const char* real, const char* name) {
    mcp::ToolSpec slow = *tools.find(real);
    slow.name = name;
    slow.handler = [run = slow.handler](const Json& a, mcp::ToolContext& ctx) {
        auto out = run(a, ctx);
        while (!ctx.expired()) std::this_thread::sleep_for(milliseconds(5));
        return out;
    };
    mcp::addBuiltin(tools, std::move(slow));
}

// Ways to lose the answer of a tool that has done its work. Refuse: the tool itself refuses after it stored, as a draft of a whole
// song does when a later stage fails.
enum class Lose { Time, Size, Form, Error, Refuse };

void addLosing(mcp::ToolRegistry& tools, const char* real, const char* name, Lose how) {
    mcp::ToolSpec spec = *tools.find(real);
    spec.name = name;
    spec.handler = [run = spec.handler, how](const Json& a, mcp::ToolContext& ctx) {
        auto out = run(a, ctx);
        switch (how) {
            case Lose::Time:
                while (!ctx.expired()) std::this_thread::sleep_for(milliseconds(5));
                break;
            case Lose::Size: return mcp::errorOutcome("mcp.inspect.too_large: the result exceeds 256 KiB; request a smaller page or range");
            case Lose::Form: out = mcp::ToolOutcome{Json::object(), false, {}}; break;
            case Lose::Error: throw std::runtime_error("planned");
            case Lose::Refuse: return mcp::errorOutcome("test.later_stage: a later stage failed");
        }
        return out;
    };
    mcp::addBuiltin(tools, std::move(spec));
}

const char* codeOf(Lose how) {
    switch (how) {
        case Lose::Size: return "mcp.inspect.too_large: ";
        case Lose::Form: return "mcp.tool.bad_output: ";
        case Lose::Error: return "mcp.tool.internal_error: ";
        default: return "test.later_stage: a later stage failed";
    }
}

// True when the refusal has its code, names every one of `stored`, and does not make the client call again.
bool honest(const Answer& r, Lose how, const std::set<std::string>& stored) {
    std::printf("%s\n", r.text.c_str());
    bool good = r.refused && startsWith(r.text, codeOf(how)) && has(r.text, "do not send the call again") && !has(r.text, "retry") &&
                !has(r.text, "request a smaller");
    for (const auto& s : stored) good = good && has(r.text, s);
    return good;
}

// The memory store, with a switch that makes every later read fail.
class SwitchStore : public ws::WorkspaceStore {
public:
    ws::MemoryWorkspaceStore memory;
    bool broken = false;
    Result<std::unique_ptr<ws::StoreReader>> read() override {
        if (broken) return Error{"ws.store.io", "planned"};
        return memory.read();
    }
    Result<std::unique_ptr<ws::StoreTransaction>> write() override { return memory.write(); }
    bool readOnly() const override { return memory.readOnly(); }
};

// A song with one part. Main and the branch "idea" changed different notes, so the merge has no conflict.
struct Song {
    SwitchStore store;
    std::optional<ws::WorkspaceService> service;
    mcp::ToolRegistry tools = mcp::builtinRegistry();

    static Composition score(int first, int second) {
        Composition c;
        Section s;
        s.label = s.type = "verse";
        s.startBar = 0;
        s.bars = 4;
        c.sections.push_back(s);
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        for (int bar = 0; bar < 4; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * 1920;
            n.duration = 960;
            n.pitch = 60 + bar + (bar == 1 ? first : 0) + (bar == 2 ? second : 0);
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        return c;
    }
    void save(const std::string& branch, const Composition& c) {
        ws::ChangeRequest r;
        r.branch = branch;
        r.baseToken = token(branch);
        r.proposed = ws::envelopeFromScore(c).value();
        r.kind = ws::ChangeKind::ManualEdit;
        r.reason = "fixture";
        if (!service->commit(r, ws::Actor::user()).ok()) throw std::runtime_error("the fixture was not saved");
    }
    Song() {
        service.emplace(ws::WorkspaceService::create(store, "song").take());
        save("main", score(0, 0));
        if (!service->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) throw std::runtime_error("no branch");
        save("idea", score(5, 0));
        save("main", score(0, 3));
        mcp::registerSongWorkspaceTools(tools);
        mcp::registerSongMergeTools(tools);
    }
    std::string token(const std::string& branch) { return service->snapshot(branch).value().token.str(); }
    std::string version(const std::string& branch) { return service->snapshot(branch).value().revision.id.str(); }
    std::set<std::string> branches() {
        std::set<std::string> names;
        for (const auto& b : service->branches().value()) names.insert(b.name);
        return names;
    }
    Json mergeArgs(const std::string& base, bool apply) {
        return mgtest::args({{"from", Json("idea")}, {"into", Json("main")}, {"base_revision", Json(base)}, {"apply", Json(apply)}});
    }
    Answer call(milliseconds limit, const std::string& tool, const Json& a) { return callTool(&*service, tools, limit, tool, a); }
};

// User Story 4, scenarios 1, 2, 3 and 5: the person's song.
int merge() {
    for (Lose how : {Lose::Time, Lose::Size, Lose::Form, Lose::Error}) {
        Song s;
        addLosing(s.tools, "song.merge", "test.lost_merge", how);
        const std::string before = s.token("main");
        const auto r = s.call(milliseconds(400), "test.lost_merge", s.mergeArgs(before, true));
        const std::string after = s.token("main");
        CHECK(after != before);  // the merge is stored
        if (how == Lose::Time) {
            std::printf("late merge: %s\n", r.text.substr(0, 160).c_str());
            CHECK(!r.refused && !has(r.text, "retry"));
            CHECK(r.result["result"]["token"].asString() == after && r.result["result"]["revision"].asString() == s.version("main"));
        } else {
            CHECK(honest(r, how, {"stored during this call: branch main at version " + s.version("main"), after}));
        }
    }
    // The same for an assistant's candidate that is promoted into the song.
    for (Lose how : {Lose::Size, Lose::Form, Lose::Error}) {
        Song s;
        addLosing(s.tools, "song.promote", "test.lost_promote", how);
        const std::string before = s.token("main");
        const auto saved = ws::saveCandidate(*s.service, s.service->snapshot("main").value(), "assistant/c", ws::envelopeFromScore(Song::score(0, 9)).value(),
                                             "assistant", "a higher third bar");
        CHECK(saved.ok() && s.token("main") == before);
        const auto args = [&](bool apply) {
            return mgtest::args({{"candidate_revision", Json(saved->revision.str())}, {"candidate_hash", Json(saved->hash)}, {"into", Json("main")},
                                 {"base_revision", Json(before)}, {"apply", Json(apply)}});
        };
        const auto preview = s.call(kPlenty, "test.lost_promote", args(false));
        CHECK(preview.refused && startsWith(preview.text, codeOf(how)) && has(preview.text, "; nothing was stored") && s.token("main") == before);
        const auto r = s.call(kPlenty, "test.lost_promote", args(true));
        CHECK(s.token("main") != before);  // the candidate is in the song
        CHECK(honest(r, how, {"stored during this call: branch main at version " + s.version("main"), s.token("main")}));
    }
    {  // Stored, but the save was reported as failed: the tool refuses with its own words.
        Song s;
        const std::string before = s.token("main");
        s.store.memory.reportNextCommitFailedForTest();
        const auto r = s.call(kPlenty, "song.merge", s.mergeArgs(before, true));
        std::printf("%s\n", r.text.c_str());
        CHECK(s.token("main") != before);
        CHECK(r.refused && startsWith(r.text, "ws.store.io: ") && has(r.text, s.token("main")) && has(r.text, "do not send the call again"));
    }
    {  // Nothing stored: a refusal of the tool itself is as before, a lost answer says so.
        Song s;
        addLosing(s.tools, "song.merge", "test.lost_preview", Lose::Error);
        const std::string old = s.token("main");
        s.save("main", Song::score(0, 4));
        const std::string before = s.token("main");
        const auto moved = s.call(kPlenty, "song.merge", s.mergeArgs(old, true));
        std::printf("%s\n", moved.text.c_str());
        CHECK(moved.refused && startsWith(moved.text, "ws.service.stale: ") && !has(moved.text, "stored during this call") &&
              !has(moved.text, "do not send the call again"));
        const auto preview = s.call(kPlenty, "test.lost_preview", s.mergeArgs(before, false));
        CHECK(preview.refused && preview.text == "mcp.tool.internal_error: internal tool error; nothing was stored");
        CHECK(s.token("main") == before);
    }
    {  // The store can no longer be read: the server does not guess.
        Song s;
        mcp::ToolSpec spec = *s.tools.find("song.merge");
        spec.name = "test.unreadable";
        spec.handler = [run = spec.handler, &s](const Json& a, mcp::ToolContext& ctx) -> mcp::ToolOutcome {
            (void)run(a, ctx);
            s.store.broken = true;
            throw std::runtime_error("planned");
        };
        mcp::addBuiltin(s.tools, std::move(spec));
        const auto r = s.call(kPlenty, "test.unreadable", s.mergeArgs(s.token("main"), true));
        std::printf("%s\n", r.text.c_str());
        CHECK(r.refused && startsWith(r.text, "private.refused: ") && has(r.text, "It is not known whether something was stored") && !has(r.text, "nothing was stored"));
    }
    return 0;
}

// User Story 4, scenarios 2, 3 and 4: candidates, songs of a session, drafts of the song, and a session that is gone.
int lost() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    for (Lose how : {Lose::Size, Lose::Form, Lose::Error}) {
        mcp::ToolRegistry tools = f.registry();
        addLosing(tools, "edit.apply", "test.lost_apply", how);
        const auto before = candidates(f, o.session);
        const auto r = callTool(f.ws(), tools, kPlenty, "test.lost_apply", withPatch(o, "BASS"));
        std::set<std::string> added;
        for (const auto& id : candidates(f, o.session))
            if (!before.count(id)) added.insert("candidate " + id);
        CHECK(added.size() == 1);
        CHECK(honest(r, how, added));
        for (const auto& id : before) CHECK(!has(r.text, id));  // only what this call stored
        const auto none = callTool(f.ws(), tools, kPlenty, "test.lost_apply", withPatch(o, "NOPE"));
        std::printf("%s\n", none.text.c_str());
        CHECK(none.refused && startsWith(none.text, codeOf(how)) && has(none.text, "; nothing was stored") && !has(none.text, "stored during"));
    }
    {
        mcp::ToolRegistry tools = f.registry();
        addLosing(tools, "workspace.create_song", "test.lost_song", Lose::Error);
        addLosing(tools, "workspace.close_session", "test.lost_close", Lose::Error);
        const auto r = callTool(f.ws(), tools, kPlenty, "test.lost_song",
                                mgtest::args({{"session_id", Json(o.session)}, {"title", Json("Song")}, {"mgl", Json(mgtest::kSmallPlan)}}));
        const auto& songs = f.ws()->session(o.session)->songs;
        CHECK(songs.size() == 1);
        const std::string id = songs.begin()->first;
        const auto opened = callTool(f.ws(), tools, kPlenty, "workspace.open_song", mgtest::args({{"session_id", Json(o.session)}, {"song_id", Json(id)}}));
        CHECK(!opened.refused);
        CHECK(honest(r, Lose::Error, {"song " + id, opened.result["revision"].asString()}));
        const auto closed = callTool(f.ws(), tools, kPlenty, "test.lost_close", mgtest::args({{"session_id", Json(o.session)}}));
        CHECK(f.ws()->session(o.session) == nullptr);
        CHECK(honest(closed, Lose::Error, {"no longer there: session " + o.session}));
        CHECK(!has(closed.text, "candidate ") && !has(closed.text, "song "));  // the session stands for its content
    }
    for (Lose how : {Lose::Size, Lose::Refuse}) {
        Song s;
        addLosing(s.tools, "song.propose", "test.lost_propose", how);
        const auto before = s.branches();
        const std::string base = s.token("main");
        const auto r = s.call(kPlenty, "test.lost_propose",
                              mgtest::args({{"base_revision", Json(base)}, {"score", Json(toJson(Song::score(0, 7)).dump())}, {"reason", Json("higher")}}));
        std::set<std::string> added;
        for (const auto& name : s.branches())
            if (!before.count(name)) added.insert("branch " + name + " at version " + s.version(name));
        CHECK(added.size() == 1 && s.token("main") == base);
        CHECK(honest(r, how, added));
        CHECK(!has(r.text, "branch main"));
    }
    return 0;
}

// A song made from a chart, and a patch of its lead that chart.patch keeps for the person to apply.
struct ChartSong {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> service;
    mcp::ToolRegistry tools = mcp::builtinRegistry();

    ChartSong() {
        service.emplace(ws::WorkspaceService::create(store, "chart").take());
        const char* text = "SONG \"Kept patch\"\nTEMPO 100\nMETRE 4/4\nSWING 55\nSEED 7\n\nPAT lead TPT\nM A4 4 B4 4 r 8\n\nPAT kit KIT\nkick X... x... x... ....\n\n"
                           "SECTION \"A\" bars=2\n1-2 lead, kit\n\nEND OF SONG\n";
        if (!ws::chartproj::importChart(*service, "main", text, chart::Dialect::Funk, "test-writer", ws::Actor::user()).ok()) throw std::runtime_error("no chart song");
    }
    Json patch() {
        const ws::Snapshot head = service->snapshot("main").value();
        const Composition& song = head.envelope.score;
        const std::string text = ws::chartproj::chartSourceOf(song).value();
        const auto block = orch::chartpatch::findBlock(text, chart::Dialect::Funk, {"PAT", "lead"}).value();
        std::int64_t lane = 0;
        for (const auto& t : song.tracks)
            for (const auto& n : t.notes)
                if (n.motifId.rfind("chart:lead#", 0) == 0) lane = static_cast<std::int64_t>(t.id);
        Json a = Json::parse(R"({"block":{"kind":"PAT","name":"lead"},"new_block":"PAT lead TPT\nM A4 4 C5 4 r 8","fields":["pitch"],)"
                             R"("scope":{"lanes":[)" + std::to_string(lane) + R"(],"begin":0,"end":1000000}})").value();
        a["project_id"] = Json(head.workspace.str());
        a["base_revision"] = Json(head.revision.id.str());
        a["source_sha256"] = Json(sha256Hex(text));
        a["old_block_sha256"] = Json(sha256Hex(orch::chartpatch::blockText(text, block)));
        return a;
    }
    // The kept patches, as the studio and `studio chart` list them.
    std::set<std::string> kept() {
        const auto flow = orch::CandidateFlow::open(*service, "main");
        if (!flow.ok()) throw std::runtime_error("the kept candidates cannot be read");
        std::set<std::string> ids;
        for (const auto& c : flow.value().list()) ids.insert("kept candidate " + c.record.id);
        return ids;
    }
    Answer call(const std::string& tool, const Json& a) { return callTool(&*service, tools, kPlenty, tool, a); }
};

// User Story 4, scenarios 2, 3 and 6: a kept patch is an entry in the song's list, not a branch.
int patch() {
    for (Lose how : {Lose::Size, Lose::Form, Lose::Error, Lose::Refuse}) {
        ChartSong s;
        addLosing(s.tools, "chart.patch", "test.lost_patch", how);
        Json stale = s.patch();
        stale["base_revision"] = Json("rev_old");
        const auto none = s.call("test.lost_patch", stale);
        std::printf("%s\n", none.text.c_str());
        CHECK(s.kept().empty());
        CHECK(none.refused && startsWith(none.text, codeOf(how)) && !has(none.text, "stored during this call"));
        CHECK(how == Lose::Refuse || has(none.text, "; nothing was stored"));
        const auto r = s.call("test.lost_patch", s.patch());
        const auto stored = s.kept();
        CHECK(stored.size() == 1);
        CHECK(honest(r, how, stored));
        CHECK(!has(r.text, "nothing was stored") && !has(r.text, "branch "));
    }
    {  // Stored, but the save was reported as failed: the tool says "refused" in its result.
        ChartSong s;
        s.store.reportNextCommitFailedForTest();
        const auto r = s.call("chart.patch", s.patch());
        std::printf("%s\n", r.text.c_str());
        const auto stored = s.kept();
        CHECK(stored.size() == 1 && !r.refused && r.result["verdict"].asString() == "refused");
        const auto& reasons = r.result["refusals"].asArray();
        CHECK(reasons.size() == 1 && reasons[0]["code"].asString() == "ws.store.io");
        const std::string why = reasons[0]["message"].asString();
        CHECK(has(why, "stored during this call: " + *stored.begin()) && has(why, "do not send the call again") && has(r.text, *stored.begin()));
    }
    {  // A patch that is kept, and one that is refused with nothing kept: both answers are the tool's own.
        ChartSong s;
        Json stale = s.patch();
        stale["base_revision"] = Json("rev_old");
        const auto refused = s.call("chart.patch", stale);
        CHECK(refused.result["verdict"].asString() == "refused" && s.kept().empty() && !has(refused.text, "stored during this call") &&
              !has(refused.text, "do not send the call again"));
        const auto r = s.call("chart.patch", s.patch());
        CHECK(r.result["verdict"].asString() == "staged" && !has(r.text, "stored during this call"));
        CHECK(s.kept() == std::set<std::string>{"kept candidate " + r.result["candidate"].asString()});
    }
    return 0;
}

// User Story 1: a search that the time limit ends. How long a search takes depends on the machine, so the limit grows until the
// search stops between its first accepted version and its end; every answer on the way must be honest as well.
int search() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    Json a = songOf(o);
    a["base_revision"] = Json(o.revision);
    a["genes"] = Json::parse(R"([{"track":"BASS","section":"A","strategies":["bass_octave","bass_walking","bass_root_fifth"]}])").value();
    a["objectives"] = Json::parse(R"([{"metric":"pitch.range_semitones","sense":"more"}])").value();
    a["population"] = Json(16);
    a["generations"] = Json(8);
    a["max_evaluations"] = Json(64);
    a["keep"] = Json(2);
    a["seed"] = Json(42);
    bool stoppedByTime = false;
    int unsaid = 0;  // refusals that do not say that nothing was stored
    std::set<std::string> before;
    for (double limit = 1; limit < 120000 && !stoppedByTime; limit = limit * 1.3 + 1) {
        const auto r = callTool(f.ws(), f.registry(), milliseconds(static_cast<int>(limit)), "evolve.search", a);
        const auto after = candidates(f, o.session);
        if (r.refused) {
            std::printf("limit %d ms: %s\n", static_cast<int>(limit), r.text.c_str());
            CHECK(startsWith(r.text, "mcp.tool.timeout: "));
            CHECK(after == before);  // a refusal stored nothing
            if (!has(r.text, "nothing was stored")) ++unsaid;
            continue;
        }
        std::set<std::string> named = before;
        for (const auto& s : r.result["stored"].asArray()) named.insert(s["candidate_id"].asString());
        CHECK(named.size() > before.size());
        CHECK(named == after);  // the answer names every candidate that candidate.list shows, and no other
        const std::string stop = r.result["report"]["stop_reason"].asString();
        std::printf("limit %d ms: %s, %zu candidate(s) named\n", static_cast<int>(limit), stop.c_str(), named.size() - before.size());
        CHECK(stop == "deadline");  // the search is not over yet: smaller limits come first
        CHECK(!r.result["replay"]["deterministic"].asBool(true));
        stoppedByTime = true;
    }
    CHECK(stoppedByTime);
    CHECK(unsaid == 0);
    return 0;
}

// User Stories 2 and 3: every storing tool, then the tools that only read or export.
int otherTools() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    mcp::ToolRegistry tools = f.registry();
    addSlow(tools, "edit.apply", "test.slow_apply");
    addSlow(tools, "score.summary", "test.slow_summary");
    addSlow(tools, "export.midi", "test.slow_export");

    // Late with a result: the answer is the tool's own and names the candidate.
    const auto kept = callTool(f.ws(), tools, milliseconds(400), "test.slow_apply", withPatch(o, "BASS"));
    std::printf("late result: %s\n", kept.text.substr(0, 120).c_str());
    CHECK(!kept.refused);
    const auto stored = candidates(f, o.session);
    CHECK(stored == std::set<std::string>{kept.result["candidate_id"].asString()});

    // Late with a refusal: the tool's own reason.
    const auto refusal = callTool(f.ws(), tools, milliseconds(400), "test.slow_apply", withPatch(o, "NOPE"));
    std::printf("late refusal: %s\n", refusal.text.c_str());
    CHECK(refusal.refused && startsWith(refusal.text, "mcp.edit."));
    CHECK(candidates(f, o.session) == stored);

    // No time left before the start: the tool does not run.
    for (const char* tool : {"edit.apply", "test.slow_apply"}) {
        const auto r = callTool(f.ws(), tools, milliseconds(-1), tool, withPatch(o, "BASS"));
        std::printf("no time left: %s\n", r.text.c_str());
        CHECK(candidates(f, o.session) == stored);
        CHECK(r.refused && startsWith(r.text, "mcp.tool.timeout: ") && has(r.text, "nothing was stored"));
    }

    // Reading and exporting tools keep their time limit.
    for (const char* tool : {"test.slow_summary", "test.slow_export"}) {
        const auto r = callTool(f.ws(), tools, milliseconds(50), tool, songOf(o));
        CHECK(r.refused && r.text == "mcp.tool.timeout: tool exceeded its time budget; retry with a smaller request");
        CHECK(!callTool(f.ws(), tools, kPlenty, std::string(tool) == "test.slow_summary" ? "score.summary" : "export.midi", songOf(o)).refused);
    }
    return 0;
}

// MG-4283: the approval sentence, and that what it says is so.
int approval() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const auto r = callTool(f.ws(), f.registry(), kPlenty, "edit.apply", withPatch(o, "BASS"));
    CHECK(!r.refused);
    const std::string said = r.result["approval"].asString();
    std::printf("approval: %s\n", said.c_str());
    CHECK(!has(said, "user action"));  // the studio cannot apply this candidate: it never sees it
    for (const char* part : {"is gone when the session closes", "the MidiGenesis studio cannot see it", "export.midi", "export.render", "midigenesis_ws_mcp", "The project and its file are unchanged"}) CHECK(has(said, part));
    // The way out that it names works before the session closes, and not after.
    Json a = songOf(o);
    a["candidate_id"] = r.result["candidate_id"];
    CHECK(!callTool(f.ws(), f.registry(), kPlenty, "export.midi", a).refused);
    CHECK(!callTool(f.ws(), f.registry(), kPlenty, "workspace.close_session", mgtest::args({{"session_id", Json(o.session)}})).refused);
    CHECK(callTool(f.ws(), f.registry(), kPlenty, "export.midi", a).refused);
    return 0;
}
// MG-4283: storage full of proposals. No tool discards a proposal, so the message may not only say "discard candidates".
int storage() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    const auto call = [&](const char* tool, const Json& a) { return callTool(f.ws(), f.registry(), kPlenty, tool, a); };
    const auto made = call("workspace.create_song", mgtest::args({{"session_id", Json(o.session)}, {"title", Json("Song")}, {"mgl", Json(mgtest::kSmallPlan)}}));
    CHECK(!made.refused);
    Json song = mgtest::args({{"session_id", Json(o.session)}, {"song_id", made.result["song_id"]}, {"base_revision", made.result["revision"]}});
    Json revise = song;
    revise["transaction"] = Json(R"({"mgl_patch":1,"base_revision":"r1-x","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})");
    std::string proposal;
    Answer full;
    for (int i = 0; i < 100 && !full.refused; ++i) {
        full = call("workspace.revise_song", revise);
        if (!full.refused) proposal = full.result["proposal_id"].asString();
    }
    std::printf("full: %s\n", full.text.c_str());
    CHECK(full.refused && startsWith(full.text, "mcp.workspace.too_many_candidates: ") && !proposal.empty());
    for (const char* part : {"candidate.discard", "workspace.commit_song", "a proposal cannot be discarded"}) CHECK(has(full.text, part));
    // The same words when a candidate finds no room.
    CHECK(has(call("edit.apply", withPatch(o, "BASS")).text, "workspace.commit_song"));
    // What it names works: a committed proposal makes room for one candidate, and a discarded candidate for the next.
    Json commit = song;
    commit["proposal_id"] = Json(proposal);
    CHECK(!call("workspace.commit_song", commit).refused);
    const auto kept = call("edit.apply", withPatch(o, "BASS"));
    CHECK(!kept.refused);
    CHECK(call("edit.apply", withPatch(o, "BASS")).refused);
    CHECK(!call("candidate.discard", mgtest::args({{"session_id", Json(o.session)}, {"candidate_id", kept.result["candidate_id"]}})).refused);
    CHECK(!call("edit.apply", withPatch(o, "BASS")).refused);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mcp_late_answer_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "late") {
            // Both parts run, so one log shows every fault.
            const int a = search(), b = otherTools();
            if (a || b) return 1;
        } else if (mode == "merge") {
            if (merge()) return 1;
        } else if (mode == "lost") {
            if (lost()) return 1;
        } else if (mode == "patch") {
            if (patch()) return 1;
        } else if (mode == "approval") {
            if (approval()) return 1;
        } else if (mode == "storage") {
            if (storage()) return 1;
        } else {
            std::fprintf(stderr, "usage: mcp_late_answer_check late|merge|lost|patch|approval|storage\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_late_answer_check: %s\n", e.what());
        return 1;
    }
    std::printf("mcp_late_answer_check: OK\n");
    return 0;
}
