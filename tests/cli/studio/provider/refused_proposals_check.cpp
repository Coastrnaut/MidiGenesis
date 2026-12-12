// MG-1260: core.studio_budget_refused_proposals. `studio budget show` lists the spend of proposals refused as stale or
// locked, per budget session, beside (not inside) the session usage. Role runs are charged with --session; the mock
// provider reports 800 input and 100 output tokens per reply (0 USD). Qt-free, in-memory song, 0 outbound connections.
// Planted failures: the refused spend only merged into the session usage (no line), a later accepted or rejected proposal
// still listed, an attempt counted twice in the total, a dry run recorded as a refusal.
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

mg::Composition seed() {
    mg::Composition c;
    c.title = "Refused proposals check";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = mg::TrackRole::Bass;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Json usage() {
    Json u = Json::object();
    u["input_tokens"] = 800;
    u["output_tokens"] = 100;
    return u;
}

// Two replies: one song_propose call, then the end of the turn; each reports 800/100 tokens.
fs::path proposeScript(const fs::path& file, const std::string& token, const mg::Composition& c) {
    Json input = Json::object();
    input["base_revision"] = token;
    input["score"] = mg::toJson(c).dump();
    input["reason"] = "bass change";
    Json call = Json::object();
    call["id"] = "call_1";
    call["name"] = "song_propose";
    call["input"] = input;
    Json calls = Json::array();
    calls.push(call);
    Json first = Json::object();
    first["text"] = "";
    first["stop_reason"] = "tool_use";
    first["tool_calls"] = calls;
    first["usage"] = usage();
    Json second = Json::object();
    second["text"] = "staged";
    second["stop_reason"] = "end_turn";
    second["usage"] = usage();
    Json replies = Json::array();
    replies.push(first);
    replies.push(second);
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = replies;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = "refused-proposals-check";
    d["replies"] = authored;
    writeFile(file, d.dump());
    return file;
}

struct Projects {
    std::map<std::string, std::shared_ptr<ws::MemoryWorkspaceStore>> stores;
};

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

struct Song {
    std::shared_ptr<Projects> projects = std::make_shared<Projects>();
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    Song() {
        auto svc = ws::WorkspaceService::create(*store, "Refused proposals check").value();
        auto snap = svc.snapshot("main").value();
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(seed()).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        if (!svc.commit(req, ws::Actor::user()).ok()) std::printf("FAIL seed commit\n");
        projects->stores["p"] = store;
        host.program = "studio_budget_refused_proposals_check";
        auto pr = projects;
        host.openProject = [pr](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
            auto it = pr->stores.find(dir);
            if (it == pr->stores.end()) return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
            st::ProjectAccess a;
            a.store = it->second;
            return a;
        };
    }
    ws::Snapshot head() { return ws::WorkspaceService::open(*store).value().snapshot("main").value(); }
    RunOut run(std::vector<std::string> args) {
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        args.push_back("--project");
        args.push_back("p");
        args.push_back("--json");
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        r.err = err.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
    void lockNote(std::size_t i) {
        auto svc = ws::WorkspaceService::open(*store).value();
        auto snap = svc.snapshot("main").value();
        mg::Composition c = snap.envelope.score;
        c.tracks[0].notes[i].locked = true;
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::LockChange, "lock", "song", {}};
        if (!svc.commit(req, ws::Actor::user()).ok()) std::printf("FAIL lock commit\n");
    }
    // Stages one proposal raising note `i` through a role run; `session` empty runs it uncharged.
    std::string stage(const fs::path& dir, std::size_t i, const std::string& name, const std::string& session) {
        const auto h = head();
        mg::Composition c = h.envelope.score;
        c.tracks[0].notes[i].pitch += 1;
        const auto script = proposeScript(dir / (name + ".mock.json"), h.token.str(), c);
        std::vector<std::string> args{"studio", "role", "run", "bass_specialist", "--task", "raise note " + std::to_string(i), "--provider",
                                      "mock:" + script.generic_string()};
        if (!session.empty()) {
            args.push_back("--session");
            args.push_back(session);
        }
        const RunOut r = run(args);
        EXPECT(r.code == 0 && r.result()["proposals"].size() == 1, "stage " + name + ": exit " + std::to_string(r.code) + " " + r.out.substr(0, 600));
        if (!session.empty()) EXPECT(r.result()["provider_attempts"].size() == 2, "stage " + name + " records two attempts");
        return r.result()["proposals"].size() == 1 ? r.result()["proposals"].asArray()[0]["id"].asString() : std::string();
    }
};

const Json* sessionOf(const RunOut& r, const std::string& label) {
    for (const auto& s : r.result()["sessions"].asArray())
        if (s["label"].asString() == label) return &s;
    return nullptr;
}

const Json* lineOf(const Json& session, const std::string& proposal) {
    for (const auto& l : session["refused_proposals"].asArray())
        if (l["proposal"].asString() == proposal) return &l;
    return nullptr;
}

const char* kStale = "rev_00000000-0000-0000-0000-000000000000";

}  // namespace

MG_TEST_MAIN_ARGS(studio_budget_refused_proposals_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: studio_budget_refused_proposals_check <scratch dir>\n");
        return 2;
    }
    const fs::path dir = argv[1];
    fs::create_directories(dir);
    Song song;
    RunOut r = song.run({"studio", "budget", "set", "--session", "s"});
    EXPECT(r.code == 0, "budget set " + r.out.substr(0, 300));

    // A missing session is refused before anything is sent or staged.
    {
        const auto h = song.head();
        mg::Composition c = h.envelope.score;
        c.tracks[0].notes[0].pitch += 1;
        const auto script = proposeScript(dir / "nosession.mock.json", h.token.str(), c);
        r = song.run({"studio", "role", "run", "bass_specialist", "--task", "x", "--provider", "mock:" + script.generic_string(), "--session", "nope"});
        EXPECT(r.code == 9 && r.errCode() == "studio.budget.no_session", "missing session exits 9: " + r.out.substr(0, 300));
        EXPECT(song.run({"studio", "proposals", "list"}).result()["count"].asInt() == 0, "nothing staged without the session");
    }

    const std::string a = song.stage(dir, 0, "a", "s");
    const std::string b = song.stage(dir, 2, "b", "s");
    const std::string c = song.stage(dir, 3, "c", "s");
    const std::string d = song.stage(dir, 1, "d", "");
    EXPECT(song.run({"studio", "proposals", "show", a}).result()["budget_session"].asString() == "s", "a records its budget session");
    EXPECT(song.run({"studio", "proposals", "show", a}).result()["provider_attempts"].size() == 2, "a records its attempts");
    EXPECT(!song.run({"studio", "proposals", "show", d}).result().contains("budget_session"), "an uncharged proposal has no session");

    r = song.run({"studio", "budget", "show", "--session", "s"});
    const Json* s0 = sessionOf(r, "s");
    EXPECT(s0 && (*s0)["refused_proposals"].size() == 0 && (*s0)["refused_proposals_total"]["requests"].asInt() == 0,
           "no refused proposal yet: " + r.out.substr(0, 600));
    const Json usage0 = s0 ? (*s0)["usage"] : Json();
    EXPECT(usage0["requests"].asInt() == 6 && usage0["input_tokens"].asInt() == 4800, "the three charged runs are in the usage");

    // AC-1: a stale refusal appears as its own cost line; the usage is unchanged.
    r = song.run({"studio", "proposals", "accept", a, "--base", kStale});
    EXPECT(r.code == 7 && r.errCode() == "ws.service.stale", "stale accept exits 7");
    r = song.run({"studio", "budget", "show", "--session", "s"});
    const Json* s1 = sessionOf(r, "s");
    const Json* la = s1 ? lineOf(*s1, a) : nullptr;
    EXPECT(la != nullptr, "the stale refusal is listed: " + r.out.substr(0, 800));
    if (la) {
        EXPECT((*la)["refusal"].asString() == "ws.service.stale" && (*la)["refusals"].asInt() == 1 && (*la)["role"].asString() == "bass_specialist",
               "line names the refusal and role");
        EXPECT((*la)["requests"].asInt() == 2 && (*la)["input_tokens"].asInt() == 1600 && (*la)["output_tokens"].asInt() == 200,
               "line holds the run's tokens");
        EXPECT((*la)["cost_usd"].asDouble() == 0.0 && (*la)["unknown_cost_attempts"].asInt() == 0, "mock cost 0, known");
    }
    EXPECT(s1 && (*s1)["refused_proposals_total"]["input_tokens"].asInt() == 1600 && (*s1)["refused_proposals_total"]["proposals"].asInt() == 1,
           "total equals the one line");
    EXPECT(s1 && (*s1)["usage"] == usage0, "the session usage is unchanged by a refusal");

    // A dry run refused as stale records nothing.
    r = song.run({"studio", "proposals", "accept", a, "--base", kStale, "--dry-run"});
    EXPECT(r.code == 7, "dry-run stale accept exits 7");
    r = song.run({"studio", "budget", "show", "--session", "s"});
    EXPECT(sessionOf(r, "s") && lineOf(*sessionOf(r, "s"), a) && (*lineOf(*sessionOf(r, "s"), a))["refusals"].asInt() == 1, "dry run not recorded");

    // A locked refusal carries its code; a refusal later accepted is not listed; a second refusal counts once in the total.
    song.lockNote(2);
    const auto locked = song.head();
    r = song.run({"studio", "proposals", "accept", b, "--base", locked.revision.id.str()});
    EXPECT(r.code == 7 && r.errCode() == "ws.merge.locked", "locked accept exits 7: " + r.out.substr(0, 300));
    r = song.run({"studio", "proposals", "accept", c, "--base", kStale});
    EXPECT(r.code == 7, "c refused as stale");
    r = song.run({"studio", "proposals", "accept", c, "--base", locked.revision.id.str()});
    EXPECT(r.code == 0, "c accepted on the head: " + r.out.substr(0, 300));
    r = song.run({"studio", "proposals", "accept", a, "--base", kStale});
    r = song.run({"studio", "proposals", "accept", d, "--base", kStale});
    EXPECT(r.code == 7, "uncharged d refused as stale");
    r = song.run({"studio", "budget", "show"});
    const Json* s2 = sessionOf(r, "s");
    EXPECT(s2 && (*s2)["refused_proposals"].size() == 2, "a and b listed, c (accepted) and d (uncharged) not: " + r.out.substr(0, 900));
    if (s2) {
        const Json* lb = lineOf(*s2, b);
        EXPECT(lb && (*lb)["refusal"].asString() == "ws.merge.locked", "b's line names the lock refusal");
        EXPECT(lineOf(*s2, a) && (*lineOf(*s2, a))["refusals"].asInt() == 2, "a refused twice");
        EXPECT(!lineOf(*s2, c) && !lineOf(*s2, d), "c and d not listed");
        const Json& t = (*s2)["refused_proposals_total"];
        EXPECT(t["proposals"].asInt() == 2 && t["requests"].asInt() == 4 && t["input_tokens"].asInt() == 3200 && t["output_tokens"].asInt() == 400,
               "each attempt counted once: " + t.dump());
    }

    // A refused proposal later rejected is no longer listed.
    r = song.run({"studio", "proposals", "reject", b, "--reason", "locked"});
    EXPECT(r.code == 0, "reject b");
    r = song.run({"studio", "budget", "show", "--session", "s"});
    EXPECT(sessionOf(r, "s") && (*sessionOf(r, "s"))["refused_proposals"].size() == 1 && lineOf(*sessionOf(r, "s"), a), "only a stays listed");

    if (g_failures) return 1;
    std::printf("studio_budget_refused_proposals_check: OK\n");
    return 0;
}
