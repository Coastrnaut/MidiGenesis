// MG-688: role task and proposal commands. Qt-free checks; the in-process mock provider only (labelled mock,
// never a real model), 0 outbound connections, 0 USD.
//   r6_studio_roles_check role_run        <scratch dir>                       core.r6_studio_role_run
//   r6_studio_roles_check proposal_accept <scratch dir>                       core.r6_studio_proposal_accept
//   r6_studio_roles_check merge_stale     <scratch dir>                       backlog.cap_0534.ac02_stale_proposal_merged_when_asked
//   r6_studio_roles_check dry_run_price   <scratch dir>                       backlog.cap_0033.ac01_price_dry_run_role_call_real_limit
//   r6_studio_roles_check worst_case      <scratch dir>                       backlog.cap_0062.ac01_price_role_call_real_limit_dry_run
//   r6_studio_roles_check cli <midigenesis_ws> <work dir> <transcript file>   cli.r6_studio_roles
// The in-process modes serve one in-memory workspace per --project name (a persistent-like store across commands).
// Prints "r6_studio_roles_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/provider_budget.h"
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
std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// ---------------- song and mock scripts ----------------
mg::Composition seed() {
    mg::Composition c;
    c.title = "Roles check";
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

Json proposeCall(const std::string& id, const std::string& token, const mg::Composition& c) {
    Json input = Json::object();
    input["base_revision"] = token;
    input["score"] = mg::toJson(c).dump();
    input["reason"] = "bass change";
    Json call = Json::object();
    call["id"] = id;
    call["name"] = "song_propose";
    call["input"] = input;
    return call;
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

// An mg.mock_script v1 file with the given authored replies and an optional fault on call 1.
fs::path mockScript(const fs::path& file, std::vector<Json> replies, const std::string& faultOnFirstCall = {}) {
    Json rs = Json::array();
    for (auto& r : replies) rs.push(std::move(r));
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = rs;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = "roles-check";
    d["replies"] = authored;
    if (!faultOnFirstCall.empty()) {
        Json f = Json::object();
        f["call"] = 1;
        f["fault"] = faultOnFirstCall;
        Json fs_ = Json::array();
        fs_.push(f);
        Json sched = Json::object();
        sched["format"] = "mg.fault_schedule";
        sched["version"] = 1;
        sched["id"] = "roles-check-fault";
        sched["faults"] = fs_;
        d["faults"] = sched;
    }
    writeFile(file, d.dump());
    return file;
}

// ---------------- in-process host ----------------
struct Projects {
    std::map<std::string, std::shared_ptr<ws::MemoryWorkspaceStore>> stores;
};

st::Host testHost(const std::shared_ptr<Projects>& projects) {
    st::Host h;
    h.program = "r6_studio_roles_check";
    h.openProject = [projects](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        auto it = projects->stores.find(dir);
        if (it == projects->stores.end()) return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
        st::ProjectAccess a;
        a.store = it->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

RunOut runStudio(std::vector<std::string> args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    args.push_back("--json");
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 700) + " " + r.err.substr(0, 300); }

struct Song {
    std::shared_ptr<Projects> projects = std::make_shared<Projects>();
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    Song() {
        auto svc = ws::WorkspaceService::create(*store, "Roles check").value();
        auto snap = svc.snapshot("main").value();
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(seed()).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        if (!svc.commit(req, ws::Actor::user()).ok()) std::printf("FAIL seed commit\n");
        projects->stores["p"] = store;
        host = testHost(projects);
    }
    ws::WorkspaceService service() { return ws::WorkspaceService::open(*store).value(); }
    ws::Snapshot head() { return service().snapshot("main").value(); }
    // A manual lock on note `i` of the bass track (a person's lock change on main).
    void lockNote(std::size_t i) {
        auto svc = service();
        auto snap = svc.snapshot("main").value();
        mg::Composition c = snap.envelope.score;
        c.tracks[0].notes[i].locked = true;
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::LockChange, "lock", "song", {}};
        if (!svc.commit(req, ws::Actor::user()).ok()) std::printf("FAIL lock commit\n");
    }
    // Stages one proposal through `role run` (bass_specialist) that raises note `i` by one semitone; returns its id.
    std::string stage(const fs::path& dir, std::size_t i, const std::string& name, int up = 1,
                      const std::function<void(mg::Composition&)>& also = {}) {  // MG-4156: `also` changes more (the tempo)
        const auto h = head();
        mg::Composition c = h.envelope.score;
        c.tracks[0].notes[i].pitch += up;
        if (also) also(c);
        const auto script = mockScript(dir / (name + ".mock.json"), {toolReply({proposeCall("call_1", h.token.str(), c)}), endReply("staged")});
        const RunOut r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "raise note " + std::to_string(i), "--provider",
                                    "mock:" + script.generic_string(), "--project", "p"},
                                   host);
        EXPECT(r.code == 0 && r.result()["proposals"].size() == 1, "stage " + name + ": " + describe(r));
        return r.result()["proposals"].size() == 1 ? r.result()["proposals"].asArray()[0]["id"].asString() : std::string();
    }
    std::string stateOf(const std::string& id) {
        const RunOut r = runStudio({"studio", "proposals", "show", id, "--project", "p"}, host);
        return r.result()["state"].asString();
    }
};

// MG-1101: a role run that staged a proposal and is then refused (the model declines, or the final turn without tools at
// the turn limit is not an answer). The run fails, main is unchanged, and the person can still open the unfinished work:
// the failed result and the proposal list name it, and its draft branch holds the changed note.
void unfinishedWorkAfterRefusal(const fs::path& dir) {
    for (const bool atLimit : {false, true}) {
        const std::string name = atLimit ? "refused_at_limit" : "declined";
        Song song;
        const auto before = song.head();
        mg::Composition changed = before.envelope.score;
        changed.tracks[0].notes[2].pitch += 1;
        std::vector<Json> replies{toolReply({proposeCall("call_1", before.token.str(), changed)})};
        if (atLimit) {
            // Turn 2 calls the tool without its input (answered as an error); the final turn calls a tool again.
            for (const char* id : {"call_2", "call_3"}) {
                Json call = Json::object();
                call["id"] = id;
                call["name"] = "song_propose";
                call["input"] = Json::object();
                replies.push_back(toolReply({call}));
            }
        } else {
            Json declined = endReply("");
            declined["stop_reason"] = "refusal";
            replies.push_back(declined);
        }
        const auto script = mockScript(dir / (name + ".mock.json"), replies);
        RunOut r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "raise the third note", "--provider",
                              "mock:" + script.generic_string(), "--max-turns", "2", "--project", "p"},
                             song.host);
        EXPECT(r.code == 7 && r.errCode() == "studio.role.tool_refused", name + ": exits 7 " + describe(r));
        EXPECT(r.result()["outcome"].asString() == "failed" &&
                   r.result()["failure"].asString() == (atLimit ? "tool.final_turn_invalid" : "tool.refusal"),
               name + ": the refusal is named " + describe(r));
        EXPECT(r.result()["provider_calls"].asInt() == (atLimit ? 3 : 2), name + ": nothing is resent");
        EXPECT(r.result()["main_unchanged"].asBool() && song.head().revision.id == before.revision.id, name + ": main unchanged");
        EXPECT(r.result()["proposals"].size() == 1, name + ": the failed result lists the unfinished proposal");
        if (r.result()["proposals"].size() != 1) continue;
        const std::string id = r.result()["proposals"].asArray()[0]["id"].asString();
        r = runStudio({"studio", "proposals", "list", "--project", "p"}, song.host);
        EXPECT(r.code == 0 && r.result()["count"].asInt() == 1, name + ": the proposal is in the song's list " + describe(r));
        r = runStudio({"studio", "proposals", "show", id, "--project", "p"}, song.host);
        EXPECT(r.code == 0 && r.result()["state"].asString() == "staged", name + ": the proposal opens after the refusal " + describe(r));
        auto svc = song.service();
        const auto draft = svc.snapshot(r.result()["candidate_branch"].asString());
        EXPECT(draft.ok() && draft.value().envelope.score.tracks[0].notes[2].pitch == 43, name + ": its draft branch holds the changed note");
    }
}

// MG-1375: the input limit saved for the role holds in `role run` too: one request, and the reason names the role.
void savedInputLimit(const fs::path& dir) {
    Song song;
    mg::ai::ProfileCapabilities caps;
    caps.toolUse = true;
    mg::ai::ProviderProfileRegistry reg;
    const auto local = mg::ai::makeProviderProfile(mg::ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "test-model", caps, "Local").value();
    EXPECT(reg.add(local).ok(), "a profile");
    auto c = mg::orch::defaultRoleConfiguration("bass_specialist");
    c.providerProfile = local.id;
    c.model = local.model;
    c.budget.maxRequests = 4;
    c.budget.maxLoopInputMultiple = 1;
    const auto saved = mg::orch::RoleConfigService(*song.store).save(c, 0, mg::orch::TaskActor::user(), true, reg, mg::ai::ConsentPolicy{});
    EXPECT(saved.ok(), "the role is saved");
    const auto before = song.head();
    mg::Composition changed = before.envelope.score;
    changed.tracks[0].notes[2].pitch += 1;
    const auto script = mockScript(dir / "input_limit.mock.json", {toolReply({proposeCall("call_1", before.token.str(), changed)}), endReply("done")});
    const RunOut r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "raise the third note", "--provider", "mock:" + script.generic_string(),
                                "--project", "p"},
                               song.host);
    EXPECT(r.code == 7 && r.result()["failure"].asString() == "tool.input_growth_exceeded" && r.result()["provider_calls"].asInt() == 1, describe(r));
    EXPECT(r.env["error"]["message"].asString().find("times the first request") != std::string::npos, "the limit is named " + describe(r));
    EXPECT(r.result()["proposals"].size() == 1, "the paid work is kept " + describe(r));
}

// ---------------- mode dry_run_price (MG-1319) ----------------
// What a dry run showed and what it left behind, against the first reservation of the real run.
struct PriceSeen {
    std::int64_t inputTokens = -1, outputTokens = -1;
    double costUsd = -1;
    std::int64_t providerCalls = -1;
    std::int64_t newAttempts = -1;  // attempts the call added to the budget ledger
};
std::int64_t micros(double usd) { return static_cast<std::int64_t>(usd * 1e6 + 0.5); }
std::vector<std::string> priceProblems(const PriceSeen& dry, const Json& first) {
    std::vector<std::string> p;
    if (dry.inputTokens != first["input_tokens"].asInt(-2)) p.push_back("input tokens differ");
    if (dry.outputTokens != first["output_tokens"].asInt(-2)) p.push_back("output tokens differ");
    if (micros(dry.costUsd) != micros(first["cost_usd"].asDouble(-2))) p.push_back("cost differs");
    if (dry.providerCalls != 0) p.push_back("the dry run dispatched " + std::to_string(dry.providerCalls) + " requests");
    if (dry.newAttempts != 0) p.push_back("the dry run reserved " + std::to_string(dry.newAttempts) + " attempts");
    return p;
}
std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : "; ") + x;
    return s;
}

struct PricedSong : Song {
    static constexpr const char* kPrices = R"([{"model":"studio-cli","input_per_mtok":3.0,"output_per_mtok":15.0}])";
    std::string script;
    explicit PricedSong(const fs::path& dir, const std::string& name) {
        const auto h = head();
        mg::Composition c = h.envelope.score;
        c.tracks[0].notes[0].pitch += 1;
        script = "mock:" + mockScript(dir / (name + ".mock.json"), {toolReply({proposeCall("call_1", h.token.str(), c)}), endReply("done")}).generic_string();
    }
    void budget(ws::BudgetLimitValues limits) {
        EXPECT(ws::ProviderBudgetLedger(*store).openSession("s", limits).ok(), "open the budget session");
    }
    std::int64_t attempts() { return static_cast<std::int64_t>(ws::ProviderBudgetLedger(*store).attempts("s").value().size()); }
    RunOut call(bool dry, bool session = true, const std::string& prices = kPrices) {
        std::vector<std::string> a{"studio", "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", script, "--project", "p"};
        if (session) a.insert(a.end(), {"--session", "s"});
        if (!prices.empty()) a.insert(a.end(), {"--prices", prices});
        if (dry) a.push_back("--dry-run");
        return runStudio(a, host);
    }
    // One dry run with everything it could have left behind.
    PriceSeen dryPrice(Json* price = nullptr) {
        const auto had = attempts();
        const auto main = head().revision.id;
        const RunOut r = call(true);
        EXPECT(r.code == 0 && r.result()["outcome"].asString() == "would_run", "dry run " + describe(r));
        EXPECT(head().revision.id == main && r.result()["proposals"].size() == 0, "the dry run changes and stages nothing");
        EXPECT(r.result()["is_mock"].asBool() && !r.result()["live"].asBool(true), "a price never makes the mock a real model");
        const RunOut listed = runStudio({"studio", "proposals", "list", "--project", "p"}, host);
        EXPECT(listed.result()["count"].asInt(-1) == 0, "no proposal record after the dry run");
        const Json& p = r.result()["price"];
        if (price) *price = p;
        return {p["input_tokens"].asInt(-1), p["output_tokens"].asInt(-1), p["cost_usd"].asDouble(-1), r.result()["provider_calls"].asInt(-1), attempts() - had};
    }
};

int modeDryRunPrice(const fs::path& dir) {
    // 1. Equal prices, nothing dispatched or reserved; the real run then charges what the dry run showed.
    {
        PricedSong song(dir, "equal");
        song.budget({10, 100000, 10000, 5000000, "USD"});
        Json price;
        const PriceSeen dry = song.dryPrice(&price);
        EXPECT(price["admission"].asString() == "would_admit" && price["dimension"].isNull() && price["budget"].isNull(), "admitted " + price.dump());
        EXPECT(price["session"].asString() == "s" && price["limits"]["max_requests"].asInt() == 10 && price["used"]["requests"].asInt(-1) == 0,
               "the session's limits and use " + price.dump());
        EXPECT(price["estimate_label"].asString() == mg::ai::kPreflightEstimateLabel, "the price is labelled an estimate");
        EXPECT(dry.inputTokens > 0 && dry.outputTokens > 0 && dry.costUsd > 0, "a price from the given prices " + price.dump());
        const RunOut real = song.call(false);
        EXPECT(real.code == 0 && real.result()["outcome"].asString() == "staged" && real.result()["provider_calls"].asInt() == 2, "real run " + describe(real));
        const Json first = real.result()["first_reservation"];
        EXPECT(first["attempt"].asString() == real.result()["provider_attempts"].asArray()[0].asString(), "first_reservation is the first attempt");
        EXPECT(priceProblems(dry, first).empty(), "dry-run price equals the real first reservation: " + joined(priceProblems(dry, first)));
        const auto used = ws::ProviderBudgetLedger(*song.store).usage("s").value();
        EXPECT(used.requests == 2 && used.unknownCostAttempts == 0, "both calls settled at a known cost");

        // Planted P1: the "dry run" is one real role call that reports its first reservation. Prices match; the count does not.
        PricedSong p1(dir, "p1");
        p1.budget({10, 100000, 10000, 5000000, "USD"});
        const RunOut sent = p1.call(false);
        const Json& f1 = sent.result()["first_reservation"];
        const PriceSeen planted{f1["input_tokens"].asInt(), f1["output_tokens"].asInt(), f1["cost_usd"].asDouble(), sent.result()["provider_calls"].asInt(),
                                p1.attempts()};
        const auto c1 = priceProblems(planted, first);
        EXPECT(planted.inputTokens == dry.inputTokens && micros(planted.costUsd) == micros(dry.costUsd), "P1: the planted price matches");
        EXPECT(c1.size() == 2, "P1: matching prices with a real dispatch are rejected: " + joined(c1));
        // Planted P2: the priced request without its tool definitions.
        mg::ai::StructuredRequest bare;
        bare.turns = {{"user", "raise the first note", {}, {}}};
        PriceSeen p2 = dry;
        p2.inputTokens = mg::ai::estimateInputTokensUpperBound(bare);
        EXPECT(!priceProblems(p2, first).empty(), "P2: a price without the offered tools is rejected");
    }
    // 2. Refusals: the dry run's verdict is the real run's, for each kind of limit.
    struct Refusal {
        const char* name;
        ws::BudgetLimitValues session, role;  // role: all 0 = no role budget
        const char* dimension;
        const char* budget;
    };
    const Refusal refusals[] = {
        {"input", {10, 50, 0, 0, "USD"}, {}, "input_tokens", "session"},
        {"output", {10, 0, 100, 0, "USD"}, {}, "output_tokens", "session"},
        {"cost", {10, 0, 0, 10, "USD"}, {}, "cost", "session"},
        {"role", {10, 0, 0, 0, "USD"}, {0, 50, 0, 0, "USD"}, "input_tokens", "role"},
    };
    for (const auto& c : refusals) {
        PricedSong song(dir, std::string("refuse_") + c.name);
        song.budget(c.session);
        if (c.role.maxInputTokens > 0)
            EXPECT(ws::ProviderBudgetLedger(*song.store).setRoleBudget("s", "bass_specialist", c.role).ok(), "set the role budget");
        Json price;
        const PriceSeen dry = song.dryPrice(&price);
        EXPECT(dry.providerCalls == 0 && dry.newAttempts == 0, std::string(c.name) + ": nothing sent or reserved");
        EXPECT(price["admission"].asString() == "would_refuse" && price["dimension"].asString() == c.dimension && price["budget"].asString() == c.budget &&
                   !price["reason"].asString().empty(),
               std::string(c.name) + ": would_refuse with its dimension and budget " + price.dump());
        const RunOut real = song.call(false);
        EXPECT(real.code == 10 && real.result()["failure"].asString() == "budget.persistent_refused" && song.attempts() == 0,
               std::string(c.name) + ": the real run is refused before sending " + describe(real));
        EXPECT(!real.result().contains("first_reservation"), std::string(c.name) + ": no reservation was made");
    }
    // A used-up session: one request allowed, already spent.
    {
        PricedSong song(dir, "used_up");
        song.budget({2, 0, 0, 0, "USD"});
        EXPECT(song.call(false).code == 0, "the first run fits its two requests");
        const auto had = song.attempts();
        const RunOut r = song.call(true);
        EXPECT(r.result()["price"]["admission"].asString() == "would_refuse" && r.result()["price"]["dimension"].asString() == "requests" &&
                   r.result()["price"]["used"]["requests"].asInt() == 2 && song.attempts() == had,
               "a used-up session refuses on requests " + describe(r));
    }
    // 3. No session, no prices, wrong prices.
    {
        PricedSong song(dir, "no_session");
        RunOut r = song.call(true, false);
        EXPECT(r.code == 0 && r.result()["price"]["admission"].asString() == "no_session" && r.result()["price"]["limits"].isNull() &&
                   r.result()["price"]["cost_usd"].asDouble() > 0,
               "no session: the per-call price without limits " + describe(r));
        r = song.call(true, false, "");
        EXPECT(r.code == 0 && r.result()["price"]["cost_usd"].asDouble(-1) == 0.0 && r.result()["price"]["input_tokens"].asInt() > 0,
               "no prices: 0 USD with the real token counts " + describe(r));
        r = song.call(true);
        EXPECT(r.code == 9 && r.errCode() == "studio.budget.no_session", "an unknown session is refused " + describe(r));
        for (const bool dry : {true, false}) {
            r = song.call(dry, false, R"([{"model":"another-model","input_per_mtok":3.0,"output_per_mtok":15.0}])");
            EXPECT(r.code == 2 && r.errCode() == "studio.usage.prices", "a missing model price is refused, never 0 USD " + describe(r));
            r = song.call(dry, false, R"([{"model":"studio-cli","input_per_mtok":3.0}])");
            EXPECT(r.code == 2 && r.errCode() == "studio.usage.prices", "a price without output is refused " + describe(r));
            r = song.call(dry, false, "cheap");
            EXPECT(r.code == 2, "prices that are not a list are refused " + describe(r));
        }
        EXPECT(runStudio({"studio", "proposals", "list", "--project", "p"}, song.host).result()["count"].asInt(-1) == 0, "refusals stage nothing");
        r = song.call(false, false);
        EXPECT(r.code == 0 && !r.result().contains("first_reservation") && r.out.find("--prices changed nothing") != std::string::npos,
               "prices without a session are named as unused " + describe(r));
    }
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK dry_run_price\n");
    return 0;
}

// ---------------- mode worst_case (MG-1348) ----------------
// The dry run's worst case of the whole role run: max turns + 1 calls (the final turn without tools) at the role's limits,
// with the fixed upper-bound line in the JSON and in the text answer, with or without a session or prices.
constexpr const char* kUpperBound =
    "Upper bound: output tokens and the output part of the cost (calls x maximum output). Estimate only: input tokens and the "
    "input part of the cost; later turns add tool results.";

int modeWorstCase(const fs::path& dir) {
    const auto dryWith = [](PricedSong& song, int maxTurns, bool session, const std::string& prices) {
        std::vector<std::string> a{"studio", "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", song.script,
                                   "--project", "p", "--max-turns", std::to_string(maxTurns), "--dry-run"};
        if (session) a.insert(a.end(), {"--session", "s"});
        if (!prices.empty()) a.insert(a.end(), {"--prices", prices});
        return runStudio(a, song.host);
    };
    // 1. Max turns 2, 3 and 8 give 3, 4 and 9 calls; output = calls x the request's maximum output; cost = calls x the per-call cost.
    for (const int turns : {2, 3, 8}) {
        PricedSong song(dir, "turns_" + std::to_string(turns));
        song.budget({100, 10000000, 10000000, 500000000, "USD"});
        const auto had = song.attempts();
        const RunOut r = dryWith(song, turns, true, PricedSong::kPrices);
        EXPECT(r.code == 0 && r.result()["outcome"].asString() == "would_run", "dry run " + describe(r));
        const Json& p = r.result()["price"];
        const Json& w = p["worst_case"];
        const std::int64_t calls = turns + 1;
        EXPECT(w["calls"].asInt(-1) == calls, "max turns " + std::to_string(turns) + " gives " + std::to_string(calls) + " calls " + w.dump());
        EXPECT(p["output_tokens"].asInt(-1) == 256 && w["output_tokens"].asInt(-1) == calls * 256, "output = calls x 256 " + w.dump());
        EXPECT(w["input_tokens"].asInt(-1) == calls * p["input_tokens"].asInt(), "input = calls x the per-call estimate " + w.dump());
        EXPECT(micros(w["cost_usd"].asDouble(-1)) == calls * micros(p["cost_usd"].asDouble()), "cost = calls x the per-call cost " + w.dump());
        EXPECT(w["upper_bound"].asString() == kUpperBound, "the upper-bound line is kept " + w.dump());
        EXPECT(w["covered"].isBool() && w["covered"].asBool() && w["dimension"].isNull(), "a large session covers the worst case " + w.dump());
        EXPECT(r.result()["provider_calls"].asInt(-1) == 0 && song.attempts() == had, "nothing sent or reserved");
    }
    // 2. A session with 500 output tokens left: not covered, on output_tokens; the per-call admission of MG-1319 is unchanged.
    {
        PricedSong song(dir, "short_output");
        song.budget({100, 10000000, 500, 0, "USD"});
        const RunOut r = dryWith(song, 3, true, PricedSong::kPrices);
        const Json& p = r.result()["price"];
        const Json& w = p["worst_case"];
        EXPECT(r.code == 0 && w["covered"].isBool() && !w["covered"].asBool() && w["dimension"].asString() == "output_tokens",
               "500 output tokens left do not cover 4 x 256 " + describe(r));
        EXPECT(p["admission"].asString() == "would_admit" && p["dimension"].isNull(), "the per-call admission is unchanged " + p.dump());
        EXPECT(w["upper_bound"].asString() == kUpperBound, "the line is kept with a session " + w.dump());
    }
    // 3. No session, and no prices: covered null, cost 0 without prices, the line always present.
    {
        PricedSong song(dir, "no_session_worst");
        RunOut r = dryWith(song, 3, false, PricedSong::kPrices);
        const Json& w = r.result()["price"]["worst_case"];
        EXPECT(r.code == 0 && w["covered"].isNull() && w["dimension"].isNull() && w["calls"].asInt(-1) == 4, "no session: covered null " + describe(r));
        EXPECT(w["upper_bound"].asString() == kUpperBound, "the line is kept without a session " + w.dump());
        r = dryWith(song, 3, false, "");
        const Json& w0 = r.result()["price"]["worst_case"];
        EXPECT(r.code == 0 && w0["cost_usd"].asDouble(-1) == 0.0 && w0["output_tokens"].asInt(-1) == 4 * 256, "no prices: 0 USD " + describe(r));
        EXPECT(w0["upper_bound"].asString() == kUpperBound, "the line is kept without prices " + w0.dump());
        // The text answer (no --json) carries the line too.
        std::ostringstream out, err;
        std::istringstream in;
        const int code = st::run({"studio", "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", song.script, "--project", "p",
                                  "--max-turns", "3", "--dry-run"},
                                 song.host, out, err, in);
        EXPECT(code == 0 && out.str().find(kUpperBound) != std::string::npos, "the text answer carries the upper-bound line: " + out.str().substr(0, 400));
    }
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK worst_case\n");
    return 0;
}

// ---------------- mode output_budget (MG-1365 FR-004, CAP-0079 AC-3) ----------------
// studio role run --output-budget N --min-tool-tokens M: once less than M output tokens are left, the next request goes
// without tools (named in the events); without the option the same script runs as before; values out of range are refused
// before anything is sent.
int modeOutputBudget(const fs::path& dir) {
    const auto withUsage = [](Json reply, std::int64_t out) {
        Json u = Json::object();
        u["input_tokens"] = Json(std::int64_t(100));
        u["output_tokens"] = Json(out);
        reply["usage"] = u;
        return reply;
    };
    const auto run = [&](const std::string& name, std::vector<std::string> extra) {
        Song song;
        const auto before = song.head();
        mg::Composition changed = before.envelope.score;
        changed.tracks[0].notes[2].pitch += 1;
        const auto script = mockScript(dir / (name + ".mock.json"),
                                       {withUsage(toolReply({proposeCall("call_1", before.token.str(), changed)}), 450), withUsage(endReply("done"), 40)});
        std::vector<std::string> a{"studio", "role", "run", "bass_specialist", "--task", "raise the third note", "--provider", "mock:" + script.generic_string(),
                                   "--max-turns", "4", "--project", "p", "--events"};
        a.insert(a.end(), extra.begin(), extra.end());
        return runStudio(a, song.host);
    };
    RunOut r = run("budget", {"--output-budget", "600", "--min-tool-tokens", "200"});
    EXPECT(r.code == 0 && r.result()["provider_calls"].asInt() == 2, "budget run: two calls " + describe(r));
    EXPECT(r.err.find("tools withheld: budget left 150 < minimum call 200") != std::string::npos, "budget run: the second request went without tools " + describe(r));
    r = run("plain", {});
    EXPECT(r.code == 0 && r.result()["provider_calls"].asInt() == 2, "no budget: two calls " + describe(r));
    EXPECT(r.err.find("tools withheld") == std::string::npos, "no budget: tools are never withheld " + describe(r));
    r = run("zero", {"--output-budget", "0", "--min-tool-tokens", "200"});
    EXPECT(r.code == 0 && r.err.find("tools withheld") == std::string::npos, "budget 0 is off " + describe(r));
    for (const char* bad : {"70000"}) {
        r = run(std::string("bad") + bad, {"--output-budget", bad});
        EXPECT(r.code == 2 && r.errCode() == "studio.usage.params" && r.err.find("output_budget") != std::string::npos,
               std::string("--output-budget ") + bad + " is refused by the command's schema " + describe(r));
    }
    r = run("badmin", {"--output-budget", "600", "--min-tool-tokens", "0"});
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.params" && r.err.find("min_tool_tokens") != std::string::npos,
           "--min-tool-tokens 0 is refused by the command's schema " + describe(r));
    // The limit of every request, read from the budget ledger (it books each request's own output limit before the send):
    // budget 400, tool minimum 128, 200 then 100 tokens used -> 256 (the task's own limit), 200, then 100 without tools.
    struct Request {
        std::int64_t input = 0, output = 0;
        bool operator==(const Request&) const = default;
    };
    const auto requests = [&](const std::string& name, std::vector<std::string> extra, const std::string& secondStop, RunOut& out) {
        Song song;
        EXPECT(ws::ProviderBudgetLedger(*song.store).openSession("s", {10, 1000000, 100000, 0, "USD"}).ok(), "open the budget session");
        const auto h = song.head();
        std::vector<Json> replies;
        for (int i = 0; i < 2; ++i) {
            mg::Composition c = h.envelope.score;
            c.tracks[0].notes[static_cast<std::size_t>(i)].pitch += 1;
            replies.push_back(withUsage(toolReply({proposeCall("call_" + std::to_string(i + 1), h.token.str(), c)}), i == 0 ? 200 : 100));
        }
        if (!secondStop.empty()) replies[1]["stop_reason"] = Json(secondStop);
        replies.push_back(withUsage(endReply("done"), 40));
        const auto script = mockScript(dir / (name + ".mock.json"), replies);
        std::vector<std::string> a{"studio", "role", "run", "bass_specialist", "--task", "raise two notes", "--provider", "mock:" + script.generic_string(),
                                   "--max-turns", "4", "--project", "p", "--session", "s", "--events"};
        a.insert(a.end(), extra.begin(), extra.end());
        out = runStudio(a, song.host);
        std::vector<Request> seen;
        const auto booked = ws::ProviderBudgetLedger(*song.store).attempts("s");
        if (booked.ok())
            for (const auto& x : booked.value()) seen.push_back({x.reservedInputTokens, x.reservedOutputTokens});
        return seen;
    };
    const auto limits = [](const std::vector<Request>& v) {
        std::string s;
        for (const auto& x : v) s += (s.empty() ? "" : ",") + std::to_string(x.output);
        return s;
    };
    RunOut budgeted, plain, zero, cut;
    const auto capped = requests("limits", {"--output-budget", "400"}, "", budgeted);
    EXPECT(budgeted.code == 0 && limits(capped) == "256,200,100", "each request asks for no more than what is left: " + limits(capped) + " " + describe(budgeted));
    EXPECT(capped.size() == 3 && capped[2].input < capped[1].input, "the last request goes without the tool definitions");
    EXPECT(budgeted.err.find("tools withheld: budget left 100 < minimum call 128") != std::string::npos, "the withheld tools are named " + describe(budgeted));
    // Without the option, and with 0, every request keeps the task's own limit and its size.
    const auto noBudget = requests("free", {}, "", plain), off = requests("off", {"--output-budget", "0"}, "", zero);
    EXPECT(plain.code == 0 && limits(noBudget) == "256,256,256", "no budget: the task's own limit each time: " + limits(noBudget) + " " + describe(plain));
    EXPECT(zero.code == 0 && off == noBudget, "budget 0 books the same requests as no budget: " + limits(off));
    // A tool call in a reply that was cut off at the limit never runs, and nothing is sent after it.
    const auto stopped = requests("cut", {"--output-budget", "400"}, "max_tokens", cut);
    EXPECT(cut.code != 0 && cut.result()["failure"].asString() == "tool.arguments_truncated", "a cut-off tool call is refused " + describe(cut));
    EXPECT(stopped.size() == 2 && cut.result()["provider_calls"].asInt(-1) == 2 && cut.result()["tool_calls"].asInt(-1) == 1,
           "only the complete first call ran; no third request " + describe(cut));
    EXPECT(cut.result()["proposals"].size() == 1 && cut.result()["main_unchanged"].asBool(), "the cut-off change is not stored " + describe(cut));
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK output_budget\n");
    return 0;
}

// ---------------- mode call_limit (MG-4822) ----------------
// The check of the call limit in the result of a role run, against what the scripted provider can have answered.
int modeCallLimit(const fs::path& dir) {
    const auto noInput = [](const char* id) {  // a tool call without its input: answered as an error, and the loop goes on
        Json call = Json::object();
        call["id"] = id;
        call["name"] = "song_propose";
        call["input"] = Json::object();
        return toolReply({call});
    };
    const auto counts = [](const Json& c) {
        return std::to_string(c["at_provider"].asInt(-1)) + "/" + std::to_string(c["counted"].asInt(-1)) + "/" + std::to_string(c["reserved"].asInt(-1)) + "/" +
               std::to_string(c["limit"].asInt(-1));
    };
    const auto warned = [](const RunOut& r) { return r.env["warnings"].dump().find("the call-limit check failed") != std::string::npos; };
    const auto run = [&](const std::string& name, std::vector<Json> replies, int turns, std::vector<std::string> extra = {}, int sessionRequests = 0) {
        Song song;
        if (sessionRequests > 0) {
            ws::BudgetLimitValues limits;
            limits.maxRequests = sessionRequests;
            limits.currency = "USD";
            EXPECT(ws::ProviderBudgetLedger(*song.store).openSession("s", limits).ok(), "open the budget session");
            extra.insert(extra.end(), {"--session", "s"});
        }
        const auto script = mockScript(dir / (name + ".mock.json"), std::move(replies));
        std::vector<std::string> a{"studio", "role", "run", "bass_specialist", "--task", "x", "--provider", "mock:" + script.generic_string(),
                                   "--max-turns", std::to_string(turns), "--project", "p", "--events"};
        a.insert(a.end(), extra.begin(), extra.end());
        return runStudio(a, song.host);
    };
    // Ends before the limit.
    RunOut r = run("early", {noInput("call_1"), endReply("done")}, 4);
    Json c = r.result()["call_limit"];
    EXPECT(r.code == 0 && c["ok"].asBool() && counts(c) == "2/2/5/4" && c["reasons"].size() == 0 && !warned(r), "early end " + describe(r));
    // Ends at the limit with the final turn's answer: the limit plus one.
    r = run("limit", {noInput("call_1"), noInput("call_2"), endReply("done")}, 2);
    c = r.result()["call_limit"];
    EXPECT(r.code == 0 && c["ok"].asBool() && counts(c) == "3/3/3/2" && !warned(r), "final turn " + describe(r));
    // The final turn is no usable answer: named by the check; the command's own error is as before.
    r = run("refused", {noInput("call_1"), noInput("call_2"), noInput("call_3")}, 2);
    c = r.result()["call_limit"];
    EXPECT(r.code == 7 && r.errCode() == "studio.role.tool_refused" && r.result()["failure"].asString() == "tool.final_turn_invalid", "refused " + describe(r));
    EXPECT(!c["ok"].asBool(true) && counts(c) == "3/3/3/2" && c["reasons"].size() == 1 && c["reasons"].asArray()[0].asString() == "ceiling.final_not_text",
           "refused: the reason " + c.dump());
    EXPECT(warned(r) && r.err.find("\"event\":\"call_limit\"") != std::string::npos, "refused: a warning and an event line " + describe(r));
    // Charged to a session: the reserved requests are the ledger's attempts.
    r = run("session", {noInput("call_1"), endReply("done")}, 4, {}, 10);
    c = r.result()["call_limit"];
    EXPECT(r.code == 0 && c["ok"].asBool() && counts(c) == "2/2/2/4" && r.result()["provider_attempts"].size() == 2, "session " + describe(r));
    // The session admits one request; the second is refused here and never leaves: no hidden and no missing call.
    r = run("one", {noInput("call_1"), endReply("done")}, 4, {}, 1);
    c = r.result()["call_limit"];
    EXPECT(r.code == 10 && r.result()["failure"].asString() == "budget.persistent_refused", "one request admitted " + describe(r));
    EXPECT(c["ok"].asBool() && counts(c) == "1/1/1/4" && !warned(r), "one request admitted: the counts " + c.dump());
    // A dry run sends nothing and checks nothing.
    r = run("dry", {endReply("done")}, 4, {"--dry-run"});
    EXPECT(r.code == 0 && !r.result().contains("call_limit"), "dry run " + describe(r));
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK call_limit\n");
    return 0;
}

// ---------------- mode role_run ----------------
int modeRoleRun(const fs::path& dir) {
    Song song;
    // role list: exactly the 20 existing profiles.
    RunOut r = runStudio({"studio", "role", "list"}, song.host);
    EXPECT(r.code == 0 && r.result()["count"].asInt() == 20 && r.result()["roles"].size() == 20, "role list: 20 roles " + describe(r));
    const auto& profiles = mg::orch::builtinRoleProfiles();
    for (std::size_t i = 0; i < profiles.size() && i < r.result()["roles"].size(); ++i)
        EXPECT(r.result()["roles"].asArray()[i]["id"].asString() == profiles[i].id, "role list order: " + profiles[i].id);
    // role show: the curated subset with classes.
    r = runStudio({"studio", "role", "show", "bass_specialist"}, song.host);
    EXPECT(r.code == 0, "role show " + describe(r));
    bool hasPropose = false;
    for (const auto& t : r.result()["tools"].asArray()) {
        const std::string cls = t["class"].asString();
        EXPECT(cls == "read" || cls == "analyze" || cls == "propose", "tool class " + cls);
        hasPropose = hasPropose || (t["name"].asString() == "song.propose" && cls == "propose");
    }
    EXPECT(hasPropose && r.result()["tools"].size() <= 20, "bass_specialist offers song.propose, at most 20 tools");
    r = runStudio({"studio", "role", "show", "nosuch"}, song.host);
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.role", "unknown role exits 2 " + describe(r));

    const auto before = song.head();
    // Offline default: no provider, or offline, is refused (7) and nothing is staged.
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "tighten the bass", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.role.provider_required", "no --provider exits 7 " + describe(r));
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "tighten the bass", "--provider", "offline", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.role.provider_required", "--provider offline exits 7 " + describe(r));
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "tighten the bass", "--provider", "local:qwen", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.provider.unavailable_in_cli", "a local provider is refused " + describe(r));

    // A mock run that proposes: one staged proposal, main unchanged, --events on standard error.
    mg::Composition changed = before.envelope.score;
    changed.tracks[0].notes[0].pitch += 1;
    auto script = mockScript(dir / "propose.mock.json", {toolReply({proposeCall("call_1", before.token.str(), changed)}), endReply("one proposal")});
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", "mock:" + script.generic_string(),
                   "--events", "--project", "p"},
                  song.host);
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "staged", "mock role run stages " + describe(r));
    EXPECT(r.result()["proposals"].size() == 1, "one proposal");
    EXPECT(r.result()["provider_class"].asString() == "mock" && r.result()["is_mock"].asBool() && !r.result()["live"].asBool() &&
               r.result()["cost_usd"].asDouble() == 0.0,
           "labelled mock, 0 USD");
    EXPECT(r.result()["provider_calls"].asInt() == 2 && r.result()["tool_calls"].asInt() == 1, "two provider calls, one tool call (no resend)");
    EXPECT(r.result()["main_unchanged"].asBool() && song.head().revision.id == before.revision.id, "main head unchanged after the run");
    int eventLines = 0;
    {
        std::istringstream lines(r.err);
        for (std::string line; std::getline(lines, line);) {
            if (line.rfind("{", 0) != 0) continue;
            auto j = Json::parse(line);
            if (j.ok() && j.value()["event"].asString() == "tool_loop") ++eventLines;
        }
    }
    EXPECT(eventLines == 1, "--events: one tool-loop JSON line on standard error, got " + std::to_string(eventLines));
    EXPECT(r.parsed, "standard output keeps one envelope");
    const std::string staged = r.result()["proposals"].size() == 1 ? r.result()["proposals"].asArray()[0]["id"].asString() : std::string();
    r = runStudio({"studio", "proposals", "list", "--project", "p"}, song.host);
    EXPECT(r.code == 0 && r.result()["count"].asInt() == 1 && r.result()["proposals"].asArray()[0]["id"].asString() == staged &&
               r.result()["proposals"].asArray()[0]["state"].asString() == "staged" &&
               r.result()["proposals"].asArray()[0]["base_revision"].asString() == before.revision.id.str(),
           "the proposal record is durable in the song " + describe(r));

    // A failing provider: exit 10, one call, never resent, nothing staged.
    script = mockScript(dir / "timeout.mock.json", {toolReply({proposeCall("call_1", before.token.str(), changed)}), endReply("x")}, "timeout");
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", "mock:" + script.generic_string(),
                   "--project", "p"},
                  song.host);
    EXPECT(r.code == 10 && r.errCode().rfind("studio.provider.", 0) == 0, "a provider failure exits 10 " + describe(r));
    EXPECT(r.result()["provider_calls"].asInt() == 1 && r.result()["proposals"].size() == 0, "one call, nothing staged");

    // A tool outside the role's subset is refused in the loop: exit 7, no handler ran, nothing staged.
    Json outside = Json::object();
    outside["id"] = "call_1";
    outside["name"] = "project_delete";
    outside["input"] = Json::object();
    script = mockScript(dir / "outside.mock.json", {toolReply({outside}), endReply("x")});
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "delete everything", "--provider", "mock:" + script.generic_string(),
                   "--project", "p"},
                  song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.role.tool_refused", "a tool outside the subset exits 7 " + describe(r));
    EXPECT(r.result()["tool_calls"].asInt() == 0 && r.result()["proposals"].size() == 0, "no handler ran, nothing staged");

    // A proposal that changes locked material is refused by the workspace: nothing staged.
    song.lockNote(1);
    const auto locked = song.head();
    mg::Composition breaks = locked.envelope.score;
    breaks.tracks[0].notes[1].pitch += 1;
    script = mockScript(dir / "locked.mock.json", {toolReply({proposeCall("call_1", locked.token.str(), breaks)}), endReply("tried")});
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "change the locked note", "--provider", "mock:" + script.generic_string(),
                   "--project", "p"},
                  song.host);
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "no_proposal" && r.result()["proposals"].size() == 0,
           "a lock-breaking proposal is not staged " + describe(r));
    EXPECT(song.head().revision.id == locked.revision.id, "main unchanged");
    r = runStudio({"studio", "proposals", "list", "--project", "p"}, song.host);
    EXPECT(r.result()["count"].asInt() == 1, "still exactly one proposal");

    // Dry run: nothing is sent or staged.
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "x", "--provider", "mock:" + script.generic_string(), "--project", "p",
                   "--dry-run"},
                  song.host);
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "would_run" && r.result()["provider_calls"].asInt() == 0, "dry run sends nothing");
    // MG-1227: --content-scope (default literal-notes); statistics-only offers three tools less for this role (song.notes, song.plan, song.propose); a bad value exits 2.
    EXPECT(r.result()["content_scope"].asString() == "literal_notes", "default content scope " + describe(r));
    const std::int64_t literalTools = r.result()["tools_offered"].asInt();
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "x", "--provider", "mock:" + script.generic_string(), "--project", "p",
                   "--dry-run", "--content-scope", "statistics-only"},
                  song.host);
    EXPECT(r.code == 0 && r.result()["content_scope"].asString() == "statistics_only" && r.result()["tools_offered"].asInt() == literalTools - 3,
           "statistics-only offers the tools minus song.notes, song.plan and song.propose " + describe(r));
    r = runStudio({"studio", "role", "run", "bass_specialist", "--task", "x", "--provider", "mock:" + script.generic_string(), "--project", "p",
                   "--content-scope", "notes"},
                  song.host);
    EXPECT(r.code == 2, "an unknown content scope exits 2 " + describe(r));
    unfinishedWorkAfterRefusal(dir);
    savedInputLimit(dir);
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK role_run\n");
    return 0;
}

// ---------------- mode proposal_accept ----------------
int modeProposalAccept(const fs::path& dir) {
    Song song;
    const std::string a = song.stage(dir, 0, "a");
    const std::string b = song.stage(dir, 2, "b");
    const std::string c = song.stage(dir, 3, "c");
    const auto base = song.head();
    EXPECT(!a.empty() && !b.empty() && !c.empty() && song.stateOf(a) == "staged", "three staged proposals");
    EXPECT(base.envelope.score.tracks[0].notes[0].pitch == 40, "staging changed nothing on main");

    RunOut r = runStudio({"studio", "proposals", "accept", a, "--project", "p"}, song.host);
    EXPECT(r.code == 2, "accept without --base exits 2 " + describe(r));
    r = runStudio({"studio", "proposals", "accept", a, "--base", "rev_00000000-0000-0000-0000-000000000000", "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "ws.service.stale", "a stale base exits 7 " + describe(r));
    r = runStudio({"studio", "proposals", "accept", a, "--base", base.revision.id.str(), "--project", "p", "--dry-run"}, song.host);
    EXPECT(r.code == 0 && !r.result()["applied"].asBool(), "dry-run accept stages only " + describe(r));
    EXPECT(song.head().revision.id == base.revision.id && song.stateOf(a) == "staged", "dry run wrote nothing");

    // A person locks note 2 on main after b was staged.
    song.lockNote(2);
    const auto lockedHead = song.head();
    r = runStudio({"studio", "proposals", "accept", b, "--base", base.revision.id.str(), "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "ws.service.stale", "the old base is stale after the lock " + describe(r));
    r = runStudio({"studio", "proposals", "accept", b, "--base", lockedHead.revision.id.str(), "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "ws.merge.locked", "accept of locked material exits 7 " + describe(r));
    EXPECT(r.env["error"]["message"].asString().find("lock") != std::string::npos, "the lock is named: " + r.env["error"]["message"].asString());
    EXPECT(song.head().revision.id == lockedHead.revision.id && song.stateOf(b) == "staged", "nothing changed");

    // Accept a on the reviewed head: the only commit path.
    r = runStudio({"studio", "proposals", "accept", a, "--base", lockedHead.revision.id.str(), "--project", "p"}, song.host);
    EXPECT(r.code == 0 && r.result()["applied"].asBool(), "accept on the head exits 0 " + describe(r));
    const auto after = song.head();
    EXPECT(after.revision.id.str() == r.result()["revision"].asString(), "main head is the accepted revision");
    EXPECT(after.envelope.score.tracks[0].notes[0].pitch == 41 && after.envelope.score.tracks[0].notes[2].locked, "main holds the proposal and keeps the lock");
    EXPECT(song.stateOf(a) == "accepted", "a is accepted");
    r = runStudio({"studio", "proposals", "accept", a, "--base", after.revision.id.str(), "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.proposals.not_staged", "accepting twice exits 7 " + describe(r));

    // Reject c: a decision, the song unchanged; a decided proposal is never decided again.
    r = runStudio({"studio", "proposals", "reject", c, "--reason", "not now", "--project", "p"}, song.host);
    EXPECT(r.code == 0 && r.result()["state"].asString() == "rejected", "reject exits 0 " + describe(r));
    EXPECT(song.head().revision.id == after.revision.id, "reject changes nothing");
    r = runStudio({"studio", "proposals", "accept", c, "--base", after.revision.id.str(), "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.proposals.not_staged", "accept after reject exits 7 " + describe(r));
    r = runStudio({"studio", "proposals", "reject", c, "--project", "p"}, song.host);
    EXPECT(r.code == 7 && r.errCode() == "studio.proposals.not_staged", "reject twice exits 7 " + describe(r));
    r = runStudio({"studio", "proposals", "show", c, "--project", "p"}, song.host);
    EXPECT(r.result()["reason"].asString() == "not now", "the reason is recorded");
    r = runStudio({"studio", "proposals", "list", "--state", "staged", "--project", "p"}, song.host);
    EXPECT(r.code == 0 && r.result()["count"].asInt() == 1 && r.result()["proposals"].asArray()[0]["id"].asString() == b, "only b stays staged");
    r = runStudio({"studio", "proposals", "show", "rev_00000000-0000-0000-0000-000000000000", "--project", "p"}, song.host);
    EXPECT(r.code == 2 && r.errCode() == "studio.usage.proposal", "an unknown proposal exits 2");
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK proposal_accept\n");
    return 0;
}

// ---------------- mode merge_stale (MG-2169) ----------------
int modeMergeStale(const fs::path& dir) {
    Song song;
    const auto edit = [&](const std::function<void(mg::Composition&)>& change) {  // a person's edit on main
        auto svc = song.service();
        auto snap = svc.snapshot("main").value();
        mg::Composition c = snap.envelope.score;
        change(c);
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "edit", "song", {}};
        EXPECT(svc.commit(req, ws::Actor::user()).ok(), "the person's edit is stored");
    };
    const auto versions = [&] { return song.service().history("main", 1000).value().size(); };
    const auto pitch = [&](std::size_t i) { return song.head().envelope.score.tracks[0].notes[i].pitch; };
    const auto accept = [&](const std::string& id, const std::string& base, std::vector<std::string> more) {
        std::vector<std::string> args{"studio", "proposals", "accept", id, "--base", base, "--project", "p"};
        args.insert(args.end(), more.begin(), more.end());
        return runStudio(args, song.host);
    };
    const auto refusals = [&](const std::string& code) {  // recorded refusal events with this code
        auto rd = song.store->read();
        int n = 0;
        for (const auto& e : rd.value()->events(1000).value())
            if (e.kind == "studio.proposal.refused" && Json::parse(e.payload).value()["refusal"].asString() == code) ++n;
        return n;
    };
    // `id` was reviewed on `base`; main moved. Refused with `code`, nothing stored but the refusal, still open.
    const auto refused = [&](const std::string& id, const std::string& base, const std::string& code, const std::string& names) {
        const auto before = song.head().revision.id;
        const int recorded = refusals(code);
        const RunOut r = accept(id, base, {"--merge-stale"});
        EXPECT(r.code == 7 && r.errCode() == code, code + " expected: " + describe(r));
        EXPECT(r.env["error"]["message"].asString().find(names) != std::string::npos, "names " + names + ": " + r.env["error"]["message"].asString());
        EXPECT(song.head().revision.id == before && song.stateOf(id) == "staged", code + ": song unchanged, proposal still open");
        EXPECT(refusals(code) == recorded + 1, code + " is recorded once");
    };

    // Nothing changed since the proposal was made: as without the option.
    const std::string same = song.stage(dir, 0, "same");
    RunOut r = accept(same, song.head().revision.id.str(), {"--merge-stale"});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && r.result()["stale_check"]["status"].asString() == "not_needed",
           "unmoved song " + describe(r));
    EXPECT(pitch(0) == 41, "the proposal is in the song");

    // Disjoint: refused by default, shown by a dry run, merged when asked.
    const std::string first = song.stage(dir, 0, "first");
    const std::string second = song.stage(dir, 3, "second");
    const std::string reviewed = song.head().revision.id.str();
    edit([](mg::Composition& c) { c.tracks[0].notes[2].pitch += 5; });
    const auto newer = song.head();
    const std::size_t count = versions();
    r = accept(first, reviewed, {});
    EXPECT(r.code == 7 && r.errCode() == "ws.service.stale" && !r.result()["stale_check"].isObject(), "stale by default " + describe(r));
    const int staleRefusals = refusals("ws.service.stale");
    r = accept(first, "rev_00000000-0000-0000-0000-000000000000", {"--merge-stale", "--dry-run"});
    EXPECT(r.code == 7 && r.errCode() == "ws.service.stale", "an unknown version is stale with the option too " + describe(r));
    EXPECT(refusals("ws.service.stale") == staleRefusals, "a dry run records no refusal");
    r = accept(first, reviewed, {"--merge-stale", "--dry-run"});
    EXPECT(r.code == 0 && !r.result()["applied"].asBool() && r.result()["stale_check"]["status"].asString() == "passed", "dry run " + describe(r));
    EXPECT(versions() == count && song.stateOf(first) == "staged", "a dry run stores nothing");
    r = accept(first, reviewed, {"--merge-stale"});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && r.result()["stale_check"]["status"].asString() == "passed", "merged when asked " + describe(r));
    EXPECT(r.result()["stale_check"]["proposal_base"].asString() == reviewed &&
               r.result()["stale_check"]["head"].asString() == newer.revision.id.str(),
           "the answer names both versions " + describe(r));
    EXPECT(versions() == count + 1 && song.head().revision.parents.front() == newer.revision.id, "one new version after the newer one");
    EXPECT(pitch(0) == 42 && pitch(1) == 41 && pitch(2) == 47 && pitch(3) == 43, "both changes are in the song, nothing else");
    EXPECT(song.head().revision.reason.find("merged onto a newer version") != std::string::npos, "the history says so: " + song.head().revision.reason);
    EXPECT(song.stateOf(first) == "accepted", "the proposal is accepted");
    // The merge is one undo step: undo gives exactly the newer version, redo exactly the merged one.
    const auto merged = song.head();
    const auto step = [&](ws::ChangeKind kind) {
        auto svc = song.service();
        const auto state = svc.undoState("main").value();
        const auto target = kind == ws::ChangeKind::Undo ? state.undoTarget : state.redoTarget;
        EXPECT(target.has_value(), "there is a step to undo or redo");
        if (target)
            EXPECT(svc.restore("main", svc.snapshot("main").value().token.str(), target->str(), kind, "step", ws::Actor::user()).ok(), "the step is stored");
        return mg::toJson(song.head().envelope.score).dump();
    };
    EXPECT(step(ws::ChangeKind::Undo) == mg::toJson(newer.envelope.score).dump(), "undo gives the newer version, the person's edit included");
    EXPECT(step(ws::ChangeKind::Redo) == mg::toJson(merged.envelope.score).dump(), "redo gives the merged song");
    r = accept(first, reviewed, {"--merge-stale"});
    EXPECT(r.code == 7 && r.errCode() == "studio.proposals.not_staged", "never accepted twice " + describe(r));

    // Overlaps: the same note, then its lock.
    edit([](mg::Composition& c) { c.tracks[0].notes[3].pitch += 7; });
    refused(second, reviewed, "ws.merge.conflicts", "a note of track 'Bass' in bar 1");
    // The proposal's own version exists, but it is no version of main.
    refused(second, second, "ws.service.stale", "is not a version of main");
    const std::string third = song.stage(dir, 1, "third");
    const std::string beforeLock = song.head().revision.id.str();
    song.lockNote(1);
    refused(third, beforeLock, "ws.merge.locked", "lock on a note of track 'Bass' in bar 1");

    // The chords under the proposal changed.
    const std::string fourth = song.stage(dir, 0, "fourth");
    const std::string beforeChord = song.head().revision.id.str();
    edit([](mg::Composition& c) {
        mg::ChordEvent e;
        e.start = 0;
        e.duration = c.timeMap.ticksPerBar(0);
        e.symbol = "E";
        e.root = 4;
        e.pitchClasses = {4, 8, 11};
        c.chords.push_back(e);
    });
    refused(fourth, beforeChord, "ws.proposal.context_stale", "chords bars 1");
    // A person who reviewed the newest version accepts it as before this feature. MG-4156: the answer says that the check of changes
    // around the proposal and of clashes did not run.
    const std::string newest = song.head().revision.id.str();
    r = accept(fourth, newest, {});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && r.result()["stale_check"]["status"].asString() == "skipped",
           "accept against the newest version says the check was skipped " + describe(r));
    EXPECT(r.result()["stale_check"]["proposal_base"].asString() == beforeChord && r.result()["stale_check"]["head"].asString() == newest &&
               r.result()["stale_check"]["note"].asString().find("--merge-stale --base " + beforeChord) != std::string::npos,
           "the skipped check names both versions and how to run it " + describe(r));

    // A newer track lies just above the bass; only together with the raised note do the two cross.
    const std::string fifth = song.stage(dir, 2, "fifth", 12);
    const std::string beforeTrack = song.head().revision.id.str();
    edit([](mg::Composition& c) {
        mg::Track low = c.tracks[0];
        low.id = c.allocateId();
        low.name = "Low";
        low.role = mg::TrackRole::Other;
        low.channel = 5;
        for (auto& n : low.notes) {
            n.id = c.allocateId();
            n.locked = false;
            n.pitch += 4;
        }
        c.tracks.push_back(low);
    });
    refused(fifth, beforeTrack, "ws.proposal.semantic", "Low");

    // MG-4156: the person changes the tempo after a proposal was made: it is still merged, and the song keeps the new tempo.
    const std::string sixth = song.stage(dir, 0, "sixth");
    const std::string beforeTempo = song.head().revision.id.str();
    edit([](mg::Composition& c) { c.timeMap.setTempo(0, 100); });
    const int before0 = pitch(0);
    r = accept(sixth, beforeTempo, {"--merge-stale"});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && r.result()["stale_check"]["status"].asString() == "passed",
           "a tempo change does not make the proposal stale " + describe(r));
    EXPECT(pitch(0) == before0 + 1 && std::lround(song.head().envelope.score.timeMap.bpmAt(0)) == 100, "the proposal's note and the new tempo");
    // A proposal that set its own tempo, while the person set another: the person chooses.
    const std::string seventh = song.stage(dir, 0, "seventh", 1, [](mg::Composition& c) {
        c.timeMap.setTempo(0, 90);
        c.timeMap.setTempo(c.timeMap.barToTick(1), 80.5);
    });
    const std::string beforeClash = song.head().revision.id.str();
    edit([](mg::Composition& c) { c.timeMap.setTempo(0, 110); });
    refused(seventh, beforeClash, "ws.merge.conflicts", "both changed the tempo (the song 110 bpm, the proposal 90 bpm with 80.5 bpm from bar 2)");
    // The first way the message names: accepted on the newest version, the proposal's note comes and the song keeps its tempo.
    const int beforeSeventh = pitch(0);
    r = accept(seventh, song.head().revision.id.str(), {});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && pitch(0) == beforeSeventh + 1 &&
               std::lround(song.head().envelope.score.timeMap.bpmAt(0)) == 110,
           "accepted on the newest version: the note comes and the song keeps 110 bpm " + describe(r));
    // The second way: accepted like this, the tempo of the message is an ordinary edit; nothing is asked or refused again.
    edit([](mg::Composition& c) {
        c.timeMap.setTempo(0, 90);
        c.timeMap.setTempo(c.timeMap.barToTick(1), 80.5);
    });
    const auto tempos = song.head().envelope.score.timeMap.tempos();
    EXPECT(tempos.size() == 2 && tempos[0].microsPerQuarter == mg::TempoChange::microsFromBpm(90) &&
               tempos[1].microsPerQuarter == mg::TempoChange::microsFromBpm(80.5) && pitch(0) == beforeSeventh + 1,
           "the song has the proposal's note and its whole tempo");
    // MG-4156 SC-005: an accept against a head that has not moved since the proposal was made reports no check.
    const std::string eighth = song.stage(dir, 0, "eighth");
    r = accept(eighth, song.head().revision.id.str(), {});
    EXPECT(r.code == 0 && r.result()["applied"].asBool() && !r.result()["stale_check"].isObject(),
           "accept on an unmoved head reports no check " + describe(r));
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK merge_stale\n");
    return 0;
}

// ---------------- mode cli (midigenesis_ws) ----------------
std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        if (ch == '"') o += "\\\"";
        else o += ch;
    }
    return o + "\"";
}

struct Proc {
    int exit = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
};

Proc runProc(const std::string& exe, const std::vector<std::string>& args, const fs::path& errFile) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    Proc r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + " 2>" + quoteArg(errFile.string()) + "\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>" + quoteArg(errFile.string())).c_str(), "r");
#endif
    if (!p) return r;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int s = pclose(p);
    r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    r.err = readFile(errFile);
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

int modeCli(const std::string& wsExe, const fs::path& work, const fs::path& transcriptFile) {
    const fs::path project = work / "song";
    const fs::path errFile = work / "stderr.txt";
    std::ostringstream transcript;
    transcript << "# cli.r6_studio_roles transcript (MG-688): command -> exit, ok, error code / outcome\n";
    auto step = [&](const std::string& label, std::vector<std::string> args, int want, const std::string& wantCode = {}) {
        args.push_back("--json");
        const Proc r = runProc(wsExe, args, errFile);
        const std::string code = r.env["error"]["code"].asString();
        const std::string outcome = r.env["result"]["outcome"].asString();
        transcript << label << " -> exit " << r.exit << ", ok " << (r.env["ok"].asBool() ? "true" : "false") << ", " << (code.empty() ? outcome : code)
                   << "\n";
        EXPECT(r.parsed && r.exit == want, label + ": exit " + std::to_string(r.exit) + " want " + std::to_string(want) + " " + r.out.substr(0, 400));
        if (!wantCode.empty()) EXPECT(code == wantCode, label + ": code " + code + " want " + wantCode);
        return r;
    };
    EXPECT(runProc(wsExe, {"create", project.generic_string(), "--title", "roles cli"}, errFile).exit == 0, "create the project");
    const std::string pj = project.generic_string();
    auto list = step("role list", {"studio", "role", "list"}, 0);
    EXPECT(list.env["result"]["count"].asInt() == 20, "20 roles");
    step("role show bass_specialist", {"studio", "role", "show", "bass_specialist"}, 0);
    step("role run without --provider", {"studio", "role", "run", "bass_specialist", "--task", "write a bass line", "--project", pj}, 7,
         "studio.role.provider_required");
    auto snap = step("snapshot", {"studio", "snapshot", "--project", pj}, 0);
    const std::string head = snap.env["result"]["revision"].asString();
    const std::string token = "w1-" + std::to_string(snap.env["result"]["sequence"].asInt()) + "-" + snap.env["result"]["content_hash"].asString();
    mg::Composition c = seed();
    c.title = "roles cli";
    const auto script = mockScript(work / "propose.mock.json", {toolReply({proposeCall("call_1", token, c)}), endReply("a bass line")});
    auto run = step("role run bass_specialist --provider mock --events",
                    {"studio", "role", "run", "bass_specialist", "--task", "write a bass line", "--provider", "mock:" + script.generic_string(), "--events",
                     "--project", pj},
                    0);
    EXPECT(run.env["result"]["outcome"].asString() == "staged" && run.env["result"]["proposals"].size() == 1, "staged one proposal");
    EXPECT(run.err.find("{\"event\":\"tool_loop\"") != std::string::npos || run.err.find("\"event\": \"tool_loop\"") != std::string::npos ||
               run.err.find("tool_loop") != std::string::npos,
           "--events lines on standard error");
    const std::string id = run.env["result"]["proposals"].size() == 1 ? run.env["result"]["proposals"].asArray()[0]["id"].asString() : std::string();
    auto unchanged = step("snapshot after the run", {"studio", "snapshot", "--project", pj}, 0);
    EXPECT(unchanged.env["result"]["revision"].asString() == head && unchanged.env["result"]["notes"].asInt() == 0, "main unchanged by the run");
    step("proposals list", {"studio", "proposals", "list", "--project", pj}, 0);
    step("proposals accept stale base", {"studio", "proposals", "accept", id, "--base", "rev_00000000-0000-0000-0000-000000000000", "--project", pj}, 7,
         "ws.service.stale");
    auto acc = step("proposals accept on the head", {"studio", "proposals", "accept", id, "--base", head, "--project", pj}, 0);
    auto now = step("snapshot after accept", {"studio", "snapshot", "--project", pj}, 0);
    EXPECT(now.env["result"]["notes"].asInt() == 4 && now.env["result"]["revision"].asString() == acc.env["result"]["revision"].asString(),
           "main holds the accepted proposal");
    step("proposals accept again", {"studio", "proposals", "accept", id, "--base", now.env["result"]["revision"].asString(), "--project", pj}, 7,
         "studio.proposals.not_staged");
    auto shown = step("proposals show", {"studio", "proposals", "show", id, "--project", pj}, 0);
    EXPECT(shown.env["result"]["state"].asString() == "accepted", "the accept is recorded durably");
    writeFile(transcriptFile, transcript.str());
    if (g_failures) return 1;
    std::printf("r6_studio_roles_check: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_roles_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if ((mode == "role_run" || mode == "proposal_accept" || mode == "merge_stale" || mode == "dry_run_price" || mode == "worst_case" ||
             mode == "output_budget" || mode == "call_limit") && argc == 3) {
            const fs::path dir = fs::path(argv[2]) / mode;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            if (mode == "dry_run_price") return modeDryRunPrice(dir);
            if (mode == "worst_case") return modeWorstCase(dir);
            if (mode == "output_budget") return modeOutputBudget(dir);
            if (mode == "call_limit") return modeCallLimit(dir);
            return mode == "role_run" ? modeRoleRun(dir) : mode == "merge_stale" ? modeMergeStale(dir) : modeProposalAccept(dir);
        }
        if (mode == "cli" && argc == 5) {
            const fs::path work = argv[3];
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            return modeCli(argv[2], work, argv[4]);
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_studio_roles_check role_run|proposal_accept|merge_stale|dry_run_price|worst_case|output_budget|call_limit <scratch> | cli <midigenesis_ws> <work> <transcript>\n");
    return 2;
}
