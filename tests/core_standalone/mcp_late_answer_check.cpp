// What a tool call over MCP answers when it finishes late, with the real McpServer and real tool calls (Qt-free, no network).
//   mcp_late_answer_check late      MG-4285: a late answer names what was stored, or nothing was stored
//   mcp_late_answer_check approval  MG-4283: what edit.apply tells a person about keeping the music is true
//   mcp_late_answer_check storage   MG-4283: full storage names what can be done, and that works
#include "mg_test_main.h"
#include "mcp_fuzz.h"
#include "mcp_workspace_fixture.h"

#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <thread>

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

// One tool call to a server with this time limit. Every call has its own server; the opened song and its candidates stay in `ws`.
Answer callTool(mcp::WorkspaceSessions* ws, const mcp::ToolRegistry& tools, milliseconds limit, const std::string& tool, const Json& arguments) {
    mcp::ServerOptions o;
    o.workspace = ws;
    o.toolBudget = limit;
    for (const char* grant : {"candidate.write", "export.render"})
        if (!o.permissions.grantFromLaunch(grant).ok()) throw std::runtime_error("grant refused");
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
        } else if (mode == "approval") {
            if (approval()) return 1;
        } else if (mode == "storage") {
            if (storage()) return 1;
        } else {
            std::fprintf(stderr, "usage: mcp_late_answer_check late|approval|storage\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_late_answer_check: %s\n", e.what());
        return 1;
    }
    std::printf("mcp_late_answer_check: OK\n");
    return 0;
}
