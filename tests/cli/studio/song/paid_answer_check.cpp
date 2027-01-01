// MG-4363: from the moment a provider's answer has arrived, no way a studio command ends may lose it. The person sees
// the text (with --json in the one field `received`, without it between two marker lines on standard output) or the
// song keeps the plan it made (song status names it); the cost is booked once; the exit code tells of the error; nothing
// is sent again by itself: a rerun of song create takes a stored plan up (MG-4416) or is refused as uncertain. The raw text is never
// stored by itself (MG-4131 FR-014): no file and no record gets it, only its stop reason, length and SHA-256.
// Qt-free checks on in-memory songs (a test host maps a project name to a store), modes:
//   throw   core.mg4363.answer_after_exception: provider send and song create wrapped so that they throw after the
//           real command has received its answer; also executeRequest (studio script, album panel) and studio run,
//           which hands a line's reply on (reader AA 1); and FR-013: a kept plan's draft is named after a later
//           error (T020).
//   sweep   core.mg4363.answer_after_write_failure: every store write N of provider send and song create fails from N
//           on (a full disk) or throws at N; for each N after the send the answer is shown or kept, one attempt is
//           booked per send, and a rerun sends nothing. Swept with a valid plan, a plan refused twice and prose; the
//           replies of a refused plan are never called usable, whatever could not be stored.
//   out     core.mg4363.answer_after_out_failure: provider send --out: a missing folder is refused before the send;
//           a write that still fails after it prints the text, names the file on standard error and exits 3, also
//           beside a prose reply (reader AA 7).
//   prose   core.mg4363.prose_answer_shown: a reply that is not a JSON object (prose) is shown as it came, marked as not
//           usable, booked once, and stored nowhere (provider send, song create; with and without --json); a plan
//           refused after its repair turn, and a refused turn 0 with a cut repair reply (received_earlier, T021),
//           each not usable (reader AA 6), also when the repair turn is refused by the budget and never sent; a refused
//           turn 0 that the repair reply replaced is not shown (it is answered).
//           And (merge with MG-4260) a failed call that brought the part of an answer (refusedText): shown, cut.
//   stdout  core.mg4363.answer_stdout_fails: a failed standard output gives exit 3 and one sentence on standard error
//           that says the answer could not be shown anywhere; no file is written.
// Each block names the fault it catches as [planted: ...]; on the code before MG-4363 every mode fails.
// MG-4416: a plan that was paid for and stored, but that the flow never took up (its record failed):
//   takenup core.mg4416.taken_up: every store write fails once; where the plan was stored, --resume uses it with 0 sends and 0 bookings.
//   second  core.mg4416.second_payment: no new request while a plan waits, unless its ID is given; a new one that brings no plan
//           leaves the first one waiting.
//   damaged core.mg4416.damaged_plan: a plan whose text or parts were changed is never used; refused and unknown requests as before.
// Usage: mg4363_paid_answer_check <throw|sweep|out|prose|stdout|takenup|second|damaged> <repo root> <work dir>. Prints "mg4363_paid_answer_check: OK".
#include "mg_test_main.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/ai/provider.h"
#include "studio_core.h"
#include "studio_provider.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

constexpr const char* kSeed = "20261203";
constexpr const char* kClock = "2026-12-05T00:00:00Z";
fs::path g_root, g_work;

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::string brief(const std::string& nn) { return mg::pathToUtf8(g_root / "tests/cli/studio/song/briefs" / ("main-" + nn + ".json")); }
std::string song(const std::string& nn) { return mg::pathToUtf8(g_root / "tests/fixtures/r6/main/songs" / ("main-" + nn + ".mgl")); }

// ---------------- a store whose writes fail from write N on, or throw at write N ----------------
enum class Fault { None, FailFrom, ThrowAt };

class FaultStore final : public WorkspaceStore {
public:
    explicit FaultStore(std::shared_ptr<MemoryWorkspaceStore> inner) : inner_(std::move(inner)) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner_->read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override {
        ++writes;
        if (fault == Fault::FailFrom && writes >= at) return mg::Error{"ws.store.io", "planted: the disk is full"};
        if (fault == Fault::ThrowAt && writes == at) throw std::runtime_error("planted exception at store write " + std::to_string(at));
        return inner_->write();
    }
    bool readOnly() const override { return inner_->readOnly(); }
    ReadingOpener readingOpener() const override { return inner_->readingOpener(); }  // the private marks are read before each send
    Fault fault = Fault::None;
    int at = 0;
    int writes = 0;

private:
    std::shared_ptr<MemoryWorkspaceStore> inner_;
};

struct Seeded {
    std::int64_t ms = 1764892800000;
    std::uint64_t state = 0x4363;
};

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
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
    auto svc = WorkspaceService::create(*store, "MG-4363 paid answer", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

struct Project {
    std::shared_ptr<MemoryWorkspaceStore> inner;
    std::shared_ptr<FaultStore> store;
};
std::map<std::string, Project> g_projects;
std::map<std::string, std::string> g_dryTwins;  // project -> the song a --dry-run of it gets (the program gives it a scratch copy)

st::Host testHost() {
    st::Host h;
    h.program = "mg4363_paid_answer_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        const auto twin = dryRun ? g_dryTwins.find(dir) : g_dryTwins.end();
        auto k = g_projects.find(twin == g_dryTwins.end() ? dir : twin->second);
        if (k == g_projects.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = k->second.store;
        return a;
    };
    return h;
}

FaultStore& project(const std::string& name) {
    Project p;
    p.inner = buildFresh();
    EXPECT(p.inner != nullptr, "fixture built: " + name);
    p.store = std::make_shared<FaultStore>(p.inner);
    g_projects[name] = p;
    return *g_projects[name].store;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
};

std::string describe(const RunOut& r) {
    return "exit " + std::to_string(r.code) + " " + r.env["error"]["code"].asString() + " " + r.env["error"]["message"].asString();
}

RunOut runWith(std::vector<std::string> args, bool json, const st::Registry& registry, std::ostream* outOverride = nullptr) {
    args.insert(args.begin(), "studio");
    if (json) args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), outOverride ? *outOverride : out, err, in, registry);
    r.out = out.str();
    r.err = err.str();
    if (json) {
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
    }
    return r;
}
RunOut run(const std::vector<std::string>& args, bool json = true) { return runWith(args, json, st::builtinRegistry()); }

std::string mockScript(const std::string& name, const std::vector<std::string>& replies, const std::vector<std::string>& stops = {}, const std::string& fault = {}) {
    Json rs = Json::array();
    for (std::size_t i = 0; i < replies.size(); ++i) {
        Json r = Json::object();
        r["text"] = replies[i];
        if (i < stops.size()) r["stop_reason"] = stops[i];
        rs.push(r);
    }
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = rs;
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    if (!fault.empty()) {  // at the first call
        Json f = Json::object();
        f["call"] = 1;
        f["fault"] = fault;
        Json faults = Json::object();
        faults["format"] = "mg.fault_schedule";
        faults["version"] = 1;
        faults["id"] = name;
        faults["faults"] = Json::array();
        faults["faults"].push(f);
        d["faults"] = faults;
    }
    return "mock:" + writeFile(name + ".mock.json", d.dump());
}

std::string g_maxRequests = "10";  // of the budget session "studio"; a session keeps its limits once it is open (MG-685)
void consentAndBudget(const std::string& name) {
    auto c = run({"consent", "record", "--project", name, "--scope", "mock", "--i-agree"});
    EXPECT(c.code == 0, "consent: " + describe(c));
    auto b = run({"budget", "set", "--project", name, "--session", "studio", "--max-requests", g_maxRequests});
    EXPECT(b.code == 0, "budget: " + describe(b));
}

std::vector<std::string> create(const std::string& name, const std::string& provider, const std::string& until = "plan") {
    return {"song", "create", "--brief", brief("01"), "--until", until, "--seed", kSeed, "--clock", kClock, "--project", name, "--provider", provider};
}
std::vector<std::string> send(const std::string& name, const std::string& provider) {
    return {"provider", "send", "--project", name, "--prompt", "hi", "--provider", provider};
}

// The attempts of the budget session `studio`, read from the store itself (no fault).
std::vector<ProviderAttemptRecord> attempts(const std::string& name) {
    ProviderBudgetLedger ledger(*g_projects[name].inner);
    auto a = ledger.attempts("studio");
    return a.ok() ? a.value() : std::vector<ProviderAttemptRecord>{};
}
int dispatched(const std::string& name) {
    int n = 0;
    for (const auto& a : attempts(name)) n += a.dispatched ? 1 : 0;
    return n;
}

// The marker lines without --json (MG-4205's for a cut reply; MG-4363's for a whole reply that was not used).
std::string wholeBlock(const std::string& text) {
    return "----- start of the provider's reply: received, not used (stop reason end_turn, " + std::to_string(text.size()) + " bytes, SHA-256 " +
           mg::sha256Hex(text) + ") -----\n" + text + "\n----- end of the provider's reply: it is not stored in the song -----\n";
}

// The plan reply of the mock: the offline plan of brief 01 as {"mgl": ...}, with a marker that must never be stored.
std::string g_plan;
std::string planReply(const std::string& marker) {
    if (g_plan.empty()) {
        const std::string planFile = mg::pathToUtf8(g_work / "reply-plan.mgl");
        auto off = run({"song", "create", "--brief", brief("01"), "--until", "generate", "--input", song("01"), "--seed", kSeed, "--plan-out", planFile,
                        "--overwrite"});
        EXPECT(off.code == 0, "offline plan for the scripted reply: " + describe(off));
        g_plan = slurp(mg::pathFromUtf8(planFile));
    }
    Json j = Json::object();
    j["mgl"] = g_plan;
    j["note"] = marker;
    return j.dump();
}

// No branch of the song holds the marker (the raw text is never stored by itself).
bool storedNowhere(const std::string& name, const std::string& marker) {
    auto svc = WorkspaceService::open(*g_projects[name].inner);
    if (!svc.ok()) return false;
    auto bs = svc->branches();
    if (!bs.ok()) return false;
    for (const auto& b : bs.value()) {
        auto drafts = latestDrafts(svc.value(), b.name);
        if (!drafts.ok() || drafts->dump().find(marker) != std::string::npos) return false;
    }
    return true;
}

// The answer is accounted for: shown in `received` (with --json) or between the marker lines, or kept as the song's
// plan (song status: step plan or later, plan source model).
bool shownIn(const RunOut& r, bool json, const std::string& text) {
    return json ? r.result()["received"]["text"].asString() == text : r.out.find("\n" + text + "\n-----") != std::string::npos;
}
// Kept: song status shows the plan (step plan or later, source model), and the error names the draft (FR-013).
bool shownOrKept(const RunOut& r, bool json, const std::string& name, const std::string& text) {
    if (shownIn(r, json, text)) return true;
    auto s = run({"song", "status", "--project", name, "--brief", brief("01")});
    const std::string step = s.result()["step"].asString();
    const std::string draft = s.result()["draft"].asString();
    const bool named = json ? !draft.empty() && r.result()["draft"].asString() == draft : !draft.empty() && r.err.find(draft) != std::string::npos;
    return s.code == 0 && !step.empty() && step != "brief" && s.result()["plan"]["source"].asString() == "model" && named;
}

// ---------------- throw ----------------
// `scriptable`: also lifts the script rule that refuses every provider but the bare words mock and replay (which name no
// mock script, so today no script line can receive an answer), so that a studio run line can.
st::Registry throwingRegistry(bool scriptable = false) {
    st::Registry r;
    for (st::CommandRow row : st::builtinRegistry().rows()) {
        if (row.name == "provider send" || row.name == "song create") {
            if (scriptable) row.catalog.needsConsent = row.catalog.needsBudget = false;
            st::Handler real = row.handler;
            row.handler = [real](st::Invocation& inv) -> mg::Result<Json> {
                auto res = real(inv);
                (void)res;
                throw std::runtime_error("planted exception after the answer arrived");
            };
        }
        r.add(row);
    }
    return r;
}

void throwMode() {
    const st::Registry reg = throwingRegistry();
    // provider send: the whole reply is in the result the exception throws away.
    // [planted: run() keeps no answer outside its try -> no received, no text]
    for (const bool json : {true, false}) {
        const std::string name = json ? "throw-send-json" : "throw-send";
        project(name);
        consentAndBudget(name);
        const std::string answer = R"({"answer":"MG4363-THROW-SEND"})";
        auto r = runWith(send(name, mockScript(name, {answer})), json, reg);
        EXPECT(r.code == 1 && r.err.find("error: studio.internal: ") != std::string::npos, name + ": exit 1, studio.internal: " + r.err);
        EXPECT(r.err.find("nothing further was written") == std::string::npos && r.err.find("nothing was resent") != std::string::npos,
               name + ": the message is true after a send: " + r.err);
        EXPECT(r.err.find("MG4363-THROW-SEND") == std::string::npos, name + ": no text on standard error");
        if (json) EXPECT(r.result()["received"]["text"].asString() == answer && r.result()["received"]["sha256"].asString() == mg::sha256Hex(answer),
                         name + ": received in the error result: " + r.out);
        else EXPECT(r.out == wholeBlock(answer), name + ": the text between the marker lines: " + r.out);
        EXPECT(attempts(name).size() == 1 && dispatched(name) == 1, name + ": one attempt booked");
    }
    // song create: the plan was received and taken up; the exception must not hide it.
    // [planted: run() keeps no answer outside its try]
    for (const bool json : {true, false}) {
        const std::string name = json ? "throw-create-json" : "throw-create";
        project(name);
        consentAndBudget(name);
        const std::string reply = planReply("MG4363-THROW-CREATE");
        auto r = runWith(create(name, mockScript(name, {reply})), json, reg);
        EXPECT(r.code == 1, name + ": exit 1: " + describe(r));
        EXPECT(shownOrKept(r, json, name, reply), name + ": the plan is shown or kept: " + r.out);
        EXPECT(storedNowhere(name, "MG4363-THROW-CREATE"), name + ": the raw text is not stored");
        EXPECT(attempts(name).size() == 1, name + ": one attempt booked");
    }
    // executeRequest (studio script, album panel): the same.  [planted: executeRequest keeps no answer outside its try]
    {
        project("throw-request");
        consentAndBudget("throw-request");
        const std::string answer = R"({"answer":"MG4363-THROW-REQUEST"})";
        auto svc = WorkspaceService::open(*g_projects["throw-request"].store);
        EXPECT(svc.ok(), "throw-request: opens");
        if (svc.ok()) {
            Json req = Json::object();
            req["command"] = "provider send";
            req["params"] = Json::object();
            req["params"]["prompt"] = "hi";
            req["params"]["provider"] = mockScript("throw-request", {answer});
            st::RequestOptions opt;
            opt.projectDir = "throw-request";
            opt.store = g_projects["throw-request"].store.get();
            auto ex = st::executeRequest(reg, svc.value(), req, opt);
            EXPECT(ex.exit == 1 && ex.envelope["result"]["received"]["text"].asString() == answer, "throw-request: received in the envelope: " + ex.envelope.dump());
            EXPECT(ex.received.size() == 1 && ex.received.front().text == answer, "throw-request: the reply handed on to the script runner");
        }
    }
    // studio run (reader AA fault 1): a script line whose command throws after its answer arrived. studio run hands the
    // reply on in its own result, named by its line, and its message is true; the transcript keeps no text. Today the
    // script's provider rule stops such a line before any line runs; the test registry lifts it (throwingRegistry(true)).
    // [planted: execute() drops ex.received (studio_script.cpp) -> no received, a message that says it is returned]
    const st::Registry scriptReg = throwingRegistry(true);
    for (const bool json : {true, false}) {
        const std::string name = json ? "throw-script-json" : "throw-script";
        project(name);
        consentAndBudget(name);
        Json line = Json::object();
        line["command"] = "provider send";
        line["params"] = Json::object();
        line["params"]["prompt"] = "hi";
        line["params"]["provider"] = mockScript(name, {R"({"answer":"MG4363-THROW-SCRIPT"})"});
        const std::string script = writeFile(name + ".jsonl", line.dump() + "\n");
        const std::string transcript = mg::pathToUtf8(g_work / (name + ".transcript.jsonl"));
        auto r = runWith({"run", "--project", name, "--script", script, "--transcript", transcript}, json, scriptReg);
        EXPECT(r.code == 1 && r.err.find("studio.internal") != std::string::npos, name + ": the failed line's error, exit 1: " + r.err);
        EXPECT(r.err.find("nothing further was written") == std::string::npos && r.err.find("returned") != std::string::npos,
               name + ": the message says the reply is returned: " + r.err);
        std::string text;
        if (json) {
            const Json& got = r.result()["received"];
            text = got["text"].asString();
            EXPECT(!text.empty() && got["line"].asInt() == 1 && got["sha256"].asString() == mg::sha256Hex(text) && got["usable"].asBool(),
                   name + ": studio run's result holds the reply of line 1: " + r.out);
        } else {
            const std::string head = "----- start of the provider's reply: received, not used (script line 1, stop reason ";
            const auto at = r.out.find(head);
            EXPECT(at != std::string::npos, name + ": the reply between the marker lines, named by its line: " + r.out);
            const auto begin = r.out.find("-----\n", at + head.size());
            const auto end = r.out.find("\n----- end of the provider's reply", begin == std::string::npos ? 0 : begin);
            if (begin != std::string::npos && end != std::string::npos) text = r.out.substr(begin + 6, end - begin - 6);
            EXPECT(!text.empty(), name + ": the text stands between the lines");
        }
        EXPECT(!text.empty() && slurp(mg::pathFromUtf8(transcript)).find(text) == std::string::npos, name + ": the transcript keeps no text");
        EXPECT(attempts(name).size() == 1, name + ": one attempt booked");
    }
}

// T020 (FR-013): song create fails at a later step after the flow reached the plan step with the model's plan (another
// program makes the --plan-out file meanwhile; MG-4834: one that exists before the start is refused first). The plan is kept, so no received; the error names the draft: `draft` in the result
// with --json, else one sentence on standard error. [planted: emit without the FR-013 sentence]
void keptDraftCase() {
    for (const bool json : {true, false}) {
        const std::string name = json ? "kept-draft-json" : "kept-draft";
        project(name);
        consentAndBudget(name);
        const std::string taken = writeFile(name + ".plan.mgl", "");
        fs::remove(mg::pathFromUtf8(taken));
        st::setOutputProbeForTest([&](const auto&) { writeFile(name + ".plan.mgl", "theirs"); });
        auto args = create(name, mockScript(name, {planReply("MG4363-KEPT")}), "generate");
        for (const std::string& a : {std::string("--plan-out"), taken}) args.push_back(a);
        auto r = run(args, json);
        st::setOutputProbeForTest({});
        EXPECT(r.code == 7 && r.err.find("studio.output.exists") != std::string::npos, name + ": the later step fails: " + describe(r) + " " + r.err);
        auto s = run({"song", "status", "--project", name, "--brief", brief("01")});
        const std::string draft = s.result()["draft"].asString();
        EXPECT(!draft.empty() && s.result()["plan"]["source"].asString() == "model", name + ": song status shows the model's plan: " + s.out);
        if (json)
            EXPECT(r.result()["draft"].asString() == draft && !r.result().contains("received"), name + ": draft in the result, no received: " + r.out);
        else
            EXPECT(r.err.find("the plan made from the provider's reply is kept in the song on draft branch " + draft) != std::string::npos &&
                       r.out.find("MG4363-KEPT") == std::string::npos,
                   name + ": the sentence names the draft: " + r.err);
        EXPECT(storedNowhere(name, "MG4363-KEPT") && attempts(name).size() == 1, name + ": the raw text is not stored, booked once");
    }
}

// ---------------- sweep ----------------
// What a provider answers in one sweep, by marker, and what the replies are worth.
enum class Answer { Good, RefusedPlan, Prose };
struct Sweep {
    std::string tag;
    bool isCreate = false;
    Answer answer = Answer::Good;
};
std::string sweepReply(const Sweep& s, const std::string& marker) {
    if (s.answer == Answer::Prose) return "Here is my idea in words: " + marker;
    if (s.answer == Answer::RefusedPlan) return R"({"mgl":")" + marker + R"( this is not a plan"})";
    return s.isCreate ? planReply(marker) : R"({"answer":")" + marker + "\"}";
}

// Every reply of a run whose answer could not be used is shown, in turn order, and never called usable once the command
// knew better. The planner reads a reply only after its attempt is settled, so an exception at the settle leaves the
// last reply of a refused plan unjudged (`usable` true); an attempt that is not settled tells that case.
void checkUnusable(const RunOut& r, bool json, const Sweep& s, const std::string& name, const std::string& reply) {
    const auto booked = attempts(name);
    const std::size_t turns = booked.size();
    const bool judged = s.answer == Answer::Prose || booked.empty() || booked.back().state != AttemptState::Dispatched ||
                        r.errCode() != "studio.internal";
    if (json) {
        const Json& last = r.result()["received"];
        const Json& earlier = r.result()["received_earlier"];
        EXPECT(last["text"].asString() == reply, name + ": the last reply is shown: " + describe(r) + " " + r.out);
        // [planted: the refusal marked only when the attempt ended (studio_song.cpp) -> usable true]
        if (judged) EXPECT(last["usable"].isBool() && !last["usable"].asBool(), name + ": it is not usable: " + last.dump());
        if (dispatched(name) == 2)
            EXPECT(turns == 2 && earlier.isArray() && earlier.size() == 1 && earlier.asArray().at(0)["text"].asString() == reply &&
                       !earlier.asArray().at(0)["usable"].asBool(),
                   name + ": the first reply is shown too, not usable: " + earlier.dump());
        return;
    }
    std::size_t shown = 0;
    for (std::size_t at = r.out.find("\n" + reply + "\n-----"); at != std::string::npos; at = r.out.find("\n" + reply + "\n-----", at + 1)) ++shown;
    EXPECT(shown == static_cast<std::size_t>(dispatched(name)), name + ": each reply stands between its marker lines: " + r.out);
}

// Runs `s` once without a fault to count W writes, then for N = 1..W with each fault. For every run that ended in an
// error after the send: shown or kept, one attempt per send, no further call on a rerun.
void sweepOne(const Sweep& s) {
    const auto argsFor = [&](const std::string& n, const std::string& p) { return s.isCreate ? create(n, p) : send(n, p); };
    const std::size_t sends = s.isCreate && s.answer == Answer::RefusedPlan ? 2 : 1;  // the planner's one repair turn
    const std::string base = s.tag + "-count";
    FaultStore& counted = project(base);
    consentAndBudget(base);
    const int before = counted.writes;
    const std::string reply0 = sweepReply(s, "MG4363-SWEEP-0");
    auto ok = run(argsFor(base, mockScript(base, {reply0, reply0})));
    EXPECT((ok.code == 0) == (s.answer == Answer::Good), s.tag + ": the run without a fault: " + describe(ok));
    EXPECT(attempts(base).size() == sends, s.tag + ": the run without a fault books each send once");
    const int w = counted.writes - before;
    EXPECT(w > 0, s.tag + ": the command writes");
    if (s.isCreate && s.answer == Answer::RefusedPlan) {
        // A refusal the flow recorded is asked again on a rerun, as before.
        auto rerun = argsFor(base, mockScript(base + "-again", {reply0, reply0}));
        rerun.push_back("--resume");
        auto again = run(rerun);
        EXPECT(again.errCode() == "studio.song.plan" && attempts(base).size() == 4, s.tag + ": a recorded refusal is asked again: " + describe(again));
    }
    int afterSend = 0;
    for (const Fault f : {Fault::FailFrom, Fault::ThrowAt})
        for (const bool json : {true, false})
            for (int n = 1; n <= w; ++n) {
                const std::string name = s.tag + (f == Fault::FailFrom ? "-fail-" : "-throw-") + (json ? "j-" : "p-") + std::to_string(n);
                FaultStore& store = project(name);
                consentAndBudget(name);
                const std::string marker = "MG4363-SWEEP-" + name;
                const std::string reply = sweepReply(s, marker);
                store.fault = f;
                store.at = store.writes + n;
                auto r = runWith(argsFor(name, mockScript(name, {reply, reply})), json, st::builtinRegistry());
                store.fault = Fault::None;
                const int calls = dispatched(name);
                const std::size_t booked = attempts(name).size();
                // [planted: a second send after the first (studio_provider.cpp) -> two attempts for one answer]
                EXPECT(static_cast<std::size_t>(calls) <= sends && booked <= sends, name + ": at most one attempt booked per send");
                // A refused plan's text is kept as the draft of the refusal (MG-624), so its marker may be found.
                if (s.answer != Answer::RefusedPlan) EXPECT(storedNowhere(name, marker), name + ": the raw text is not stored");
                EXPECT(r.err.find(marker) == std::string::npos, name + ": no text on standard error");
                if (calls == 0 || (r.code == 0 && s.answer == Answer::Good)) continue;
                ++afterSend;
                // [planted: the planner's store error returned as is (studio_song.cpp:592) -> neither shown nor kept]
                // [planted: an exception in the store loses inv (studio_core.cpp:1212)]
                if (s.answer == Answer::Good) EXPECT(shownOrKept(r, json, name, reply), name + ": the answer is shown or kept: " + describe(r) + " " + r.out);
                else checkUnusable(r, json, s, name, reply);
                EXPECT(r.code != 0, name + ": the exit code tells of the error");
                if (s.isCreate) {
                    // A rerun sends nothing: refused as uncertain (exit 7, the way on named) or resumed from the kept plan.
                    // [planted: a stored plan the flow did not take up is asked again -> two attempts]
                    // [planted: a stored refusal the flow could not record is asked again -> four attempts]
                    auto rerun = argsFor(name, mockScript(name + "-again", {reply, reply}));
                    rerun.push_back("--resume");
                    auto again = run(rerun);
                    EXPECT(attempts(name).size() == booked, name + ": a rerun sends nothing: " + describe(again));
                    if (again.code != 0)
                        EXPECT(again.code == 7 && again.env["error"]["message"].asString().find("--abandon-uncertain") != std::string::npos,
                               name + ": the rerun is refused as uncertain and names the way on: " + describe(again));
                }
            }
    EXPECT(afterSend > 0, s.tag + ": some faults come after the send");
    std::printf("%s: %d writes swept, %d runs ended after the send\n", s.tag.c_str(), w, afterSend);
}

void sweepMode() {
    sweepOne({"sweep-send", false, Answer::Good});
    sweepOne({"sweep-send-prose", false, Answer::Prose});
    sweepOne({"sweep-create", true, Answer::Good});
    sweepOne({"sweep-create-refused", true, Answer::RefusedPlan});
    sweepOne({"sweep-create-prose", true, Answer::Prose});
}

// ---------------- out ----------------
void outMode() {
    project("out");
    consentAndBudget("out");
    const std::string answer = R"({"answer":"MG4363-OUT"})";
    // A missing folder is refused before the send. [planted: the folder checked only after the send -> one attempt]
    {
        const std::string missing = mg::pathToUtf8(g_work / "no-such-folder" / "run.json");
        auto args = send("out", mockScript("out-missing", {answer}));
        args.push_back("--out");
        args.push_back(missing);
        auto r = run(args);
        EXPECT(r.code == 3 && r.errCode() == "studio.io.output" && r.env["error"]["message"].asString().find("Nothing was sent") != std::string::npos,
               "out: a missing folder is refused before the send: " + describe(r));
        EXPECT(attempts("out").empty(), "out: nothing reserved or sent");
    }
    // No file can be made at the place (the probe fails): refused before the send. [planted: no probe -> one attempt]
    {
        project("out-probe");
        consentAndBudget("out-probe");
        const std::string target = mg::pathToUtf8(g_work / "out-probe.run.json");
        st::Host h = testHost();
        h.exportFaults.manifestSave = mg::platform::SaveStep::Create;
        std::vector<std::string> args = send("out-probe", mockScript("out-probe", {answer}));
        args.insert(args.begin(), "studio");
        args.push_back("--out");
        args.push_back(target);
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = st::run(args, h, out, err, in, st::builtinRegistry());
        auto j = Json::parse(out.str());
        EXPECT(code == 3 && j.ok() && j.value()["error"]["code"].asString() == "studio.io.output" &&
                   j.value()["error"]["message"].asString().find("Nothing was sent") != std::string::npos,
               "out: a place where no file can be made is refused before the send: " + out.str());
        EXPECT(attempts("out-probe").empty() && !fs::exists(mg::pathFromUtf8(target)), "out: nothing sent, no file left");
        std::size_t probes = 0;
        for (const auto& e : fs::directory_iterator(g_work)) probes += e.path().filename().string().find("out-probe.run.json.") == 0 ? 1 : 0;
        EXPECT(probes == 0, "out: the probe file is removed");
    }
    // The write fails after the send (a full disk): the text, the file named on standard error, exit 3.
    // [planted: `if (!w.ok()) return w;` (studio_provider.cpp:653) -> the reply is dropped]
    for (const bool json : {true, false}) {
        const std::string name = json ? "out-full-json" : "out-full";
        project(name);
        consentAndBudget(name);
        const std::string target = mg::pathToUtf8(g_work / (name + ".run.json"));
        st::Host h = testHost();
        h.exportFaults.manifestSave = mg::platform::SaveStep::Write;  // the save of the run file fails
        auto args = send(name, mockScript(name, {answer}));
        args.insert(args.begin(), "studio");
        args.push_back("--out");
        args.push_back(target);
        if (json) args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = st::run(args, h, out, err, in, st::builtinRegistry());
        EXPECT(code == 3 && err.str().find(target) != std::string::npos, name + ": exit 3 and the file named on standard error: " + err.str());
        if (json) {
            auto j = Json::parse(out.str());
            EXPECT(j.ok() && j.value()["result"]["received"]["text"].asString() == answer, name + ": the text in received: " + out.str());
        } else {
            EXPECT(out.str() == wholeBlock(answer), name + ": the text between the marker lines: " + out.str());
        }
        EXPECT(!fs::exists(mg::pathFromUtf8(target)), name + ": no file was written");
        EXPECT(attempts(name).size() == 1, name + ": booked once");
        // The probe really ran here (the place is fine) and was removed (reader AA: the probe-file check was empty).
        // [planted: the probe not removed -> a .mg-probe- file left]
        std::size_t left = 0;
        for (const auto& e : fs::directory_iterator(g_work)) left += e.path().filename().string().find(name + ".run.json.mg-probe-") == 0 ? 1 : 0;
        EXPECT(left == 0, name + ": no probe file is left beside the target");
    }
    // The run file fails beside a prose reply (reader AA fault 7): the run file wins (FR-007): named on standard error,
    // exit 3, and the prose is still shown. [planted: the warning only -> exit 10 and no file name]
    for (const bool json : {true, false}) {
        const std::string name = json ? "out-prose-json" : "out-prose";
        project(name);
        consentAndBudget(name);
        const std::string prose = "MG4363-OUT-PROSE: a song in words";
        const std::string target = mg::pathToUtf8(g_work / (name + ".run.json"));
        st::Host h = testHost();
        h.exportFaults.manifestSave = mg::platform::SaveStep::Write;
        auto args = send(name, mockScript(name, {prose}));
        args.insert(args.begin(), "studio");
        args.push_back("--out");
        args.push_back(target);
        if (json) args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = st::run(args, h, out, err, in, st::builtinRegistry());
        EXPECT(code == 3 && err.str().find(target) != std::string::npos && err.str().find("studio.provider.malformed_reply") != std::string::npos,
               name + ": exit 3, the file and the provider's error named: " + err.str());
        if (json) {
            auto j = Json::parse(out.str());
            EXPECT(j.ok() && j.value()["result"]["received"]["text"].asString() == prose, name + ": the prose in received: " + out.str());
        } else {
            EXPECT(out.str().find("\n" + prose + "\n-----") != std::string::npos, name + ": the prose between the marker lines: " + out.str());
        }
        EXPECT(!fs::exists(mg::pathFromUtf8(target)) && attempts(name).size() == 1, name + ": no file, booked once");
    }
}

// ---------------- prose ----------------
// MG-4260 at the merge: a provider whose call fails after part of the answer came. As the Claude adapter returns a broken
// stream: ok false, the part in refusedText, text empty. It wraps the mock, so the mock's reply is what came.
class BrokenOffProvider final : public mg::ai::ModelProvider {
public:
    explicit BrokenOffProvider(std::unique_ptr<mg::ai::ModelProvider> inner) : inner_(std::move(inner)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return inner_->isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
        mg::ai::StructuredResponse r = inner_->send(req);
        r.ok = false;
        r.refusedText = std::move(r.text);
        r.text.clear();
        r.failure = mg::ai::makeFailure(mg::ai::FailureKind::Network, "stream.incomplete", "the connection broke off during the answer");
        return r;
    }

private:
    std::unique_ptr<mg::ai::ModelProvider> inner_;
};

// provider send, but through BrokenOffProvider.
st::Registry brokenOffRegistry() {
    st::Registry r;
    for (st::CommandRow row : st::builtinRegistry().rows()) {
        if (row.name == "provider send")
            row.handler = [](st::Invocation& inv) -> mg::Result<Json> {
                if (inv.arrived) inv.arrived->on = true;
                auto p = st::resolveProvider(inv.params["provider"].asString());
                if (!p.ok()) return p.error();
                p.value().provider = std::make_unique<BrokenOffProvider>(std::move(p.value().provider));
                mg::ai::StructuredRequest req;
                req.model = "claude-test-model";
                req.maxTokens = 1000;
                mg::ai::ChatTurn t;
                t.role = "user";
                t.text = inv.params["prompt"].asString();
                req.turns.push_back(std::move(t));
                Json manifest;
                auto d = st::dispatchProvider(inv, p.value(), req, "studio", &manifest);
                if (d.ok()) return mg::Error{"test.unexpected", "the broken-off call was taken as an answer"};
                return d.error();
            };
        r.add(row);
    }
    return r;
}

void proseMode() {
    const std::string prose = "Here is my idea for the song: MG4363-PROSE, a slow verse and a loud chorus.";
    const auto proseBlock = [&](const std::string& text) {
        return "----- start of the provider's reply: not a JSON object, not usable (stop reason end_turn, " + std::to_string(text.size()) +
               " bytes, SHA-256 " + mg::sha256Hex(text) + ") -----\n" + text + "\n----- end of the provider's reply: it is not stored in the song -----\n";
    };
    // [planted: the prose text dropped by provider send (studio_provider.cpp:647) and song create (studio_song.cpp:566)]
    for (const bool create_ : {false, true})
        for (const bool json : {true, false}) {
            const std::string name = std::string(create_ ? "prose-create" : "prose-send") + (json ? "-json" : "");
            project(name);
            consentAndBudget(name);
            const std::string runFile = mg::pathToUtf8(g_work / (name + ".run.json"));
            auto args = create_ ? create(name, mockScript(name, {prose, prose})) : send(name, mockScript(name, {prose}));
            if (!create_) {
                args.push_back("--out");
                args.push_back(runFile);
            }
            auto r = run(args, json);
            EXPECT(r.code == 10 && r.err.find("studio.provider.malformed_reply") != std::string::npos, name + ": exit 10, malformed_reply: " + r.err);
            if (json) {
                const Json& got = r.result()["received"];
                EXPECT(got["text"].asString() == prose && got["usable"].isBool() && !got["usable"].asBool() &&
                           got["sha256"].asString() == mg::sha256Hex(prose) && got["bytes"].asInt() == static_cast<std::int64_t>(prose.size()),
                       name + ": the prose in received, marked not usable: " + got.dump());
            } else {
                EXPECT(r.out == proseBlock(prose), name + ": the prose between the marker lines: " + r.out);
            }
            EXPECT(r.err.find("MG4363-PROSE") == std::string::npos, name + ": no text on standard error");
            EXPECT(storedNowhere(name, "MG4363-PROSE"), name + ": the prose is stored in no record");
            if (!create_) EXPECT(slurp(mg::pathFromUtf8(runFile)).find("MG4363-PROSE") == std::string::npos, name + ": nor in the run file");
            EXPECT(attempts(name).size() == 1, name + ": booked once, no repair send for prose");
        }
    // A plan refused after its repair turn (reader AA fault 6): both replies are shown, each `usable: false`, and the marker
    // lines say "refused, not usable". (MG-624 keeps the refused plan's MGL as before, so no storedNowhere check here.)
    // [planted: the refused replies keep kind "whole" -> usable true]
    for (const bool json : {true, false}) {
        const std::string name = json ? "refused-create-json" : "refused-create";
        project(name);
        consentAndBudget(name);
        const std::string bad = R"({"mgl":"MG4363-REFUSED this is not a plan"})";
        auto r = run(create(name, mockScript(name, {bad, bad})), json);
        EXPECT(r.code != 0 && r.err.find("refused") != std::string::npos, name + ": the plan is refused: " + r.err);
        if (json) {
            const Json& last = r.result()["received"];
            const Json& earlier = r.result()["received_earlier"];
            EXPECT(last["text"].asString() == bad && last["usable"].isBool() && !last["usable"].asBool(), name + ": the repair reply, not usable: " + last.dump());
            EXPECT(earlier.isArray() && earlier.size() == 1 && earlier.asArray().at(0)["text"].asString() == bad && !earlier.asArray().at(0)["usable"].asBool(),
                   name + ": the first reply, not usable: " + earlier.dump());
        } else {
            EXPECT(r.out.find("----- start of the provider's reply: refused, not usable (stop reason ") != std::string::npos,
                   name + ": the marker lines say refused, not usable: " + r.out);
        }
        EXPECT(attempts(name).size() == 2, name + ": the plan request and its one repair turn, each booked once");
    }
    // T021: a refused turn 0, then a repair reply cut at the output limit. received is turn 1 (cut), received_earlier holds
    // turn 0 (refused, not usable); without --json both blocks stand in turn order.
    // [planted: fill() without received_earlier -> turn 0 missing] [planted: a refused reply is never marked -> usable true]
    for (const bool json : {true, false}) {
        const std::string name = json ? "repair-cut-json" : "repair-cut";
        project(name);
        consentAndBudget(name);
        const std::string bad = R"({"mgl":"MG4363-TURN0 this is not a plan"})";
        const std::string cutText = R"({"mgl":"MG4363-TURN1 cut off)";
        auto r = run(create(name, mockScript(name, {bad, cutText}, {"end_turn", "max_tokens"})), json);
        EXPECT(r.code == 10 && r.err.find("studio.provider.reply_cut") != std::string::npos, name + ": the cut repair reply, exit 10: " + r.err);
        if (json) {
            const Json& last = r.result()["received"];
            const Json& earlier = r.result()["received_earlier"];
            EXPECT(last["text"].asString() == cutText && last["turn"].asInt() == 1 && !last["usable"].asBool(), name + ": received is turn 1: " + last.dump());
            EXPECT(earlier.isArray() && earlier.size() == 1 && earlier.asArray().at(0)["text"].asString() == bad &&
                       earlier.asArray().at(0)["turn"].asInt() == 0 && !earlier.asArray().at(0)["usable"].asBool(),
                   name + ": received_earlier holds turn 0, not usable: " + earlier.dump());
        } else {
            const auto first = r.out.find("\n" + bad + "\n");
            const auto second = r.out.find("\n" + cutText + "\n");
            EXPECT(r.out.find("----- start of the provider's reply: refused, not usable (stop reason end_turn") == 0 && first != std::string::npos &&
                       second != std::string::npos && first < second && r.out.find("----- start of the cut-off reply") != std::string::npos,
                   name + ": both blocks, turn 0 first: " + r.out);
        }
        EXPECT(attempts(name).size() == 2, name + ": both turns booked once each");
    }
    // A refused turn 0 whose repair turn the budget refuses (one request left): turn 0 is shown and is not usable.
    // [planted: the refusal marked only when the attempt ended -> usable true, "received, not used"]
    for (const bool json : {true, false}) {
        const std::string name = json ? "repair-unsent-json" : "repair-unsent";
        project(name);
        auto c = run({"consent", "record", "--project", name, "--scope", "mock", "--i-agree"});
        auto b = run({"budget", "set", "--project", name, "--session", "studio", "--max-requests", "1"});
        EXPECT(c.code == 0 && b.code == 0, name + ": consent and a budget of one request");
        const std::string bad = R"({"mgl":"MG4363-UNSENT this is not a plan"})";
        auto r = run(create(name, mockScript(name, {bad, bad})), json);
        EXPECT(r.code == 9 && attempts(name).size() == 1, name + ": the repair turn is refused by the budget: " + r.err);
        if (json) {
            const Json& got = r.result()["received"];
            EXPECT(got["text"].asString() == bad && got["usable"].isBool() && !got["usable"].asBool(), name + ": turn 0 shown, not usable: " + got.dump());
        } else {
            EXPECT(r.out.find("----- start of the provider's reply: refused, not usable (stop reason ") == 0 && r.out.find("\n" + bad + "\n") != std::string::npos,
                   name + ": turn 0 between the lines that say refused, not usable: " + r.out);
        }
    }
    // A refused turn 0 that the repair reply replaced counts as answered: the song has the plan, nothing is shown.
    // [planted: a kept plan's earlier replies still listed -> received]
    for (const bool json : {true, false}) {
        const std::string name = json ? "repair-served-json" : "repair-served";
        project(name);
        consentAndBudget(name);
        const std::string bad = R"({"mgl":"MG4363-REPLACED this is not a plan"})";
        auto r = run(create(name, mockScript(name, {bad, planReply("MG4363-SERVED")})), json);
        EXPECT(r.code == 0 && attempts(name).size() == 2, name + ": the repair reply is the plan: " + describe(r) + " " + r.err);
        if (json) EXPECT(!r.result().contains("received") && !r.result().contains("received_earlier"), name + ": nothing is left to show: " + r.out);
        EXPECT(r.out.find("MG4363-REPLACED") == std::string::npos, name + ": the replaced reply is not shown");
    }
    // Merge with MG-4260: the part of an answer that came with a failed call (refusedText) is shown as cut, not usable.
    // [planted: dispatchProvider holds only the replies of a call that succeeded (studio_provider.cpp)]
    for (const bool json : {true, false}) {
        const std::string name = json ? "broken-off-json" : "broken-off";
        project(name);
        consentAndBudget(name);
        const std::string part = "MG4363-PART of an answer that broke off";
        auto r = runWith(send(name, mockScript(name, {part})), json, brokenOffRegistry());
        EXPECT(r.code != 0 && r.err.find("stream.incomplete") != std::string::npos, name + ": the call failed: " + describe(r) + " " + r.err);
        if (json) {
            const Json& got = r.result()["received"];
            EXPECT(got["text"].asString() == part && got["usable"].isBool() && !got["usable"].asBool(), name + ": the part in received, not usable: " + got.dump());
        } else {
            EXPECT(r.out.find("\n" + part + "\n-----") != std::string::npos && r.out.find("----- start of the cut-off reply") != std::string::npos,
                   name + ": the part between the marker lines of a cut reply: " + r.out);
        }
        EXPECT(r.err.find("MG4363-PART") == std::string::npos, name + ": no text on standard error");
        EXPECT(storedNowhere(name, "MG4363-PART"), name + ": the part is stored in no record");
        EXPECT(attempts(name).size() == 1, name + ": booked once, nothing sent again");
    }
}

// ---------------- stdout ----------------
struct BrokenBuf : std::streambuf {
    int overflow(int) override { return traits_type::eof(); }
    std::streamsize xsputn(const char*, std::streamsize) override { return 0; }
};

void stdoutMode() {
    // [planted: emit never checks the stream -> exit 0 or 10 and nothing said]
    const std::string answer = R"({"answer":"MG4363-STDOUT"})";
    for (const bool cut : {false, true})
        for (const bool json : {true, false}) {
            const std::string name = std::string(cut ? "stdout-cut" : "stdout-ok") + (json ? "-json" : "");
            project(name);
            consentAndBudget(name);
            BrokenBuf buf;
            std::ostream broken(&buf);
            std::size_t filesBefore = 0;
            for (const auto& e : fs::directory_iterator(g_work)) filesBefore += e.is_regular_file() ? 1 : 0;
            auto r = runWith(send(name, mockScript(name, {answer}, {cut ? "max_tokens" : "end_turn"})), json, st::builtinRegistry(), &broken);
            std::size_t filesAfter = 0;
            for (const auto& e : fs::directory_iterator(g_work)) filesAfter += e.is_regular_file() ? 1 : 0;
            EXPECT(r.code == 3, name + ": exit 3 when standard output fails: " + std::to_string(r.code));
            EXPECT(r.err.find("standard output") != std::string::npos && r.err.find("could not be shown anywhere") != std::string::npos &&
                       r.err.find(mg::sha256Hex(answer)) != std::string::npos,
                   name + ": one sentence names the loss and the SHA-256: " + r.err);
            EXPECT(r.err.find("MG4363-STDOUT") == std::string::npos, name + ": the text is not put on standard error");
            EXPECT(filesAfter == filesBefore + 1, name + ": no file written beyond the mock script");
            EXPECT(attempts(name).size() == 1, name + ": booked once");
        }
    // FR-011 holds for every studio command: one that sends nothing (consent show) also ends with exit 3 and the sentence,
    // without the part about a reply.
    {
        project("stdout-plain-command");
        BrokenBuf buf;
        std::ostream broken(&buf);
        for (const bool json : {true, false}) {
            auto r = runWith({"consent", "show", "--project", "stdout-plain-command"}, json, st::builtinRegistry(), &broken);
            EXPECT(r.code == 3 && r.err.find("error: studio.io.stdout: standard output could not be written") != std::string::npos &&
                       r.err.find("provider's reply") == std::string::npos,
                   std::string("consent show with a failed standard output") + (json ? " (json)" : "") + ": " + r.err);
        }
    }
}

// ---------------- MG-4416: a paid plan that is stored in the song, but that the flow never took up ----------------
// The person's plan has another tempo than the brief (124), so what is taken up can be told from every other plan.
std::string paidPlan(const std::string& marker) {
    auto reply = Json::parse(planReply(marker));
    std::string mgl = reply.value()["mgl"].asString();
    const auto at = mgl.find("TEMPO ");
    EXPECT(at != std::string::npos, "the scripted plan states a tempo");
    if (at != std::string::npos) mgl.replace(at, mgl.find('\n', at) - at, "TEMPO 90");
    Json j = Json::object();
    j["mgl"] = mgl;
    j["note"] = marker;
    return j.dump();
}
// Another plan that a new request brings.
std::string otherPlan() { return planReply("MG4416-OTHER"); }

std::vector<std::string> again(const std::string& name, const std::string& until, const std::vector<std::string>& more = {}) {
    std::vector<std::string> a{"song", "create", "--brief", brief("01"), "--until", until, "--seed", kSeed, "--clock", kClock, "--project", name, "--resume"};
    a.insert(a.end(), more.begin(), more.end());
    return a;
}
RunOut status(const std::string& name) { return run({"song", "status", "--project", name, "--brief", brief("01")}); }
std::string waits(const std::string& name) { return status(name).result()["waiting_plan"]["attempt"].asString(); }
bool warned(const RunOut& r, const std::string& text) {
    if (!r.env["warnings"].isArray()) return false;
    for (const auto& w : r.env["warnings"].asArray())
        if (w.asString().find(text) != std::string::npos) return true;
    return false;
}
bool says(const RunOut& r, const std::string& text) { return r.env["error"]["message"].asString().find(text) != std::string::npos; }
bool lists(const Json& ids, const std::string& id) {
    if (!ids.isArray()) return false;
    for (const auto& a : ids.asArray())
        if (a.asString() == id) return true;
    return false;
}
std::string draftsOf(const std::string& name, const std::string& draft) {
    auto svc = WorkspaceService::open(*g_projects[name].inner);
    if (!svc.ok()) return "not opened";
    auto d = latestDrafts(svc.value(), draft);
    return d.ok() ? d->dump() : d.error().message;
}

// A run without a fault: how often it writes, and what its plan is.
struct Straight {
    int writes = 0;
    Json plan;
};
const Straight& straight() {
    static const Straight s = [] {
        Straight made;
        const std::string name = "waiting-straight";
        FaultStore& store = project(name);
        consentAndBudget(name);
        const int before = store.writes;
        auto r = run(create(name, mockScript(name, {paidPlan("MG4416-STRAIGHT")})));
        EXPECT(r.code == 0, "the run without a fault: " + describe(r));
        made.writes = store.writes - before;
        made.plan = r.result()["plan"];
        EXPECT(made.plan["divergences"].size() > 0, "the plan differs from the brief: " + made.plan.dump());
        return made;
    }();
    return s;
}

// song create on a new project; store write N of the command fails.
RunOut failAt(const std::string& name, Fault fault, int n) {
    FaultStore& store = project(name);
    consentAndBudget(name);
    store.fault = fault;
    store.at = store.writes + n;
    auto r = run(create(name, mockScript(name, {paidPlan("MG4416-" + name)})));
    store.fault = Fault::None;
    return r;
}

// A song in which a paid plan waits: the last write that leaves one behind fails.
struct Waiting {
    std::string id, draft;
};
Waiting waitingSong(const std::string& name) {
    static int at = 0;
    for (int n = at ? at : straight().writes; n > 0; --n) {
        (void)failAt(name, Fault::FailFrom, n);
        auto s = status(name);
        if (const std::string id = s.result()["waiting_plan"]["attempt"].asString(); !id.empty()) {
            at = n;
            return {id, s.result()["draft"].asString()};
        }
    }
    EXPECT(false, name + ": a write fails between the arrival of the plan and the record of the flow");
    return {};
}

// The plan of the stored request is used, and nothing is sent or booked for it.
void expectTakenUp(const RunOut& r, const std::string& name, const std::string& id, std::size_t booked, bool dryRun = false) {
    const Json& plan = r.result()["plan"];
    EXPECT(r.code == 0 && r.result()["calls"].asInt() == 0 && attempts(name).size() == booked, name + ": taken up without a send: " + describe(r));
    EXPECT(plan["taken_up"].asBool() && plan["attempt"].asString() == id && plan["source"].asString() == "model", name + ": the plan of the stored request: " + plan.dump());
    EXPECT(plan["reply_count"].isInt() ? plan["reply_count"].asInt() > 0 : plan["reply_count"].asString() == "unknown", name + ": the number of replies is known or said to be unknown: " + plan.dump());
    if (dryRun) {
        EXPECT(warned(r, "the stored plan of request " + id + " would be taken up; nothing is sent"), name + ": the person is told: " + r.env["warnings"].dump());
        return;
    }
    EXPECT(warned(r, "the stored plan of request " + id + " was taken up; nothing was sent"), name + ": the person is told: " + r.env["warnings"].dump());
    EXPECT(!status(name).result().contains("waiting_plan"), name + ": no plan waits any more");
}

// Repairs the refused plan of the flow as the studio's "Show refused plan" does.
std::string repairInTheStudio(const std::string& name, const std::string& draft) {
    auto svc = WorkspaceService::open(*g_projects[name].inner);
    if (!svc.ok()) return {};
    auto b = mg::composer::loadBriefDraft(svc.value(), draft);
    mg::orch::SongSessionPlanner planner(svc.value());
    auto h = planner.history();
    if (!b.ok() || !b.value() || !h.ok() || h.value().empty()) return {};
    const std::string id = h.value().back().attempt;
    auto fixed = planner.repairRefused(id, g_plan, mg::composer::planDraftFromBrief(*b.value()), mg::orch::TaskActor::user());
    return fixed.ok() && fixed.value().status == mg::orch::LlmPlanStatus::Proposed ? id : std::string();
}
// "Approve plan" in the studio's AI song flow.
bool approveInTheStudio(const std::string& name, const Waiting& w) {
    auto svc = WorkspaceService::open(*g_projects[name].inner);
    if (!svc.ok()) return false;
    mg::orch::SongSessionPlanner planner(svc.value());
    auto v = planner.attempt(w.id);
    if (!v.ok() || !v.value() || !v.value()->draft) return false;
    mg::orch::SessionService sessions(svc->store());
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = w.draft;
    cfg.brief = "MG-4416";
    return planner.adoptAndStart(w.id, *v.value()->draft, cfg, sessions, mg::orch::TaskActor::user(), false).ok();
}

// core.mg4416.taken_up: FR-001, FR-002, FR-008, FR-009.
void takenUpMode() {
    // Every write of the command fails once; where the plan was stored before, a rerun uses it (SC-001, SC-003).
    // [planted: today's refusal -> exit 7] [planted: a new offline plan without --provider -> source offline_fallback]
    int waited = 0;
    for (const Fault f : {Fault::FailFrom, Fault::ThrowAt})
        for (int n = 1; n <= straight().writes; ++n) {
            const std::string name = std::string(f == Fault::FailFrom ? "taken-fail-" : "taken-throw-") + std::to_string(n);
            const auto failed = failAt(name, f, n);
            const auto s = status(name);
            const std::string id = s.result()["waiting_plan"]["attempt"].asString(), draft = s.result()["draft"].asString();
            if (id.empty()) continue;
            ++waited;
            // [planted: today's sentence -> "is not stored in the song"]
            EXPECT(failed.code != 0 && says(failed, "the plan made from it is stored in the song on " + draft + ": --resume takes it up and sends nothing") &&
                       !says(failed, "is not stored in the song"),
                   name + ": the error says that the plan is stored: " + describe(failed));
            EXPECT(failed.result()["received"].isObject(), name + ": the reply is shown as before");
            // [planted: status without the sentence]
            EXPECT(s.result()["waiting_plan"]["readable"].asBool() &&
                       s.result()["note"].asString().find("A paid plan waits (request " + id + "): song create --resume takes it up; nothing is sent.") != std::string::npos,
                   name + ": song status says so: " + s.result().dump());
            std::vector<std::string> more;
            if (n % 2) more = {"--provider", mockScript(name + "-again", {otherPlan()})};  // named, but not asked
            const auto r = run(again(name, "generate", more));
            expectTakenUp(r, name, id, 1);
            EXPECT(r.result()["step"].asString() == "generate" && r.result()["plan"]["text_sha256"] == straight().plan["text_sha256"] &&
                       r.result()["plan"]["divergences"] == straight().plan["divergences"],
                   name + ": the same plan with the same differences from the brief: " + r.result()["plan"].dump());
            EXPECT(r.result()["abandoned"].size() == 0, name + ": nothing was given up");
        }
    EXPECT(waited > 0, "some faults leave a plan that waits");

    {  // The record fails again; the plan goes on waiting. Then the calls that leave it where it is.
        const std::string name = "taken-again";
        const auto w = waitingSong(name);
        FaultStore& store = *g_projects[name].store;
        store.fault = Fault::FailFrom;
        store.at = store.writes + 1;
        const auto r = run(again(name, "plan"));
        store.fault = Fault::None;
        EXPECT(r.code != 0 && waits(name) == w.id && attempts(name).size() == 1, name + ": the plan goes on waiting: " + describe(r));
        EXPECT(says(r, "Nothing was sent and the plan stays in the song: give the same command with --resume again"), name + ": and says so: " + describe(r));

        const auto prompt = run(again(name, "plan", {"--provider", mockScript(name, {otherPlan()}), "--plan-prompt", "4"}));
        EXPECT(prompt.code == 2 && prompt.errCode() == "studio.usage.plan_prompt" && waits(name) == w.id, name + ": --plan-prompt can't change it: " + describe(prompt));
        EXPECT(run(again(name, "brief")).code == 0 && waits(name) == w.id, name + ": --until brief takes nothing up");
        const auto fresh = run(create(name, mockScript(name, {otherPlan()})));
        EXPECT(fresh.code == 7 && fresh.errCode() == "studio.song.exists" && waits(name) == w.id, name + ": without --resume as before: " + describe(fresh));
        EXPECT(attempts(name).size() == 1, name + ": none of these sent anything");
        expectTakenUp(run(again(name, "plan")), name, w.id, 1);
    }
    {  // A dry run shows the same (the program gives it a scratch copy of the song; here it has a song of its own).
        const std::string name = "taken-dry";
        const auto w = waitingSong(name);
        const auto copy = waitingSong(name + "-copy");  // its scratch copy: the same song, made the same way
        EXPECT(copy.id == w.id, name + ": the copy waits with the same request");
        g_dryTwins[name] = name + "-copy";
        const auto dry = run(again(name, "plan", {"--dry-run"}));
        EXPECT(dry.env["dry_run"].asBool(), name + ": a dry run: " + dry.out);
        expectTakenUp(dry, name, w.id, 1, true);
        EXPECT(waits(name) == w.id, name + ": the song itself is unchanged");
    }
    {  // A refused plan that the person repaired in the studio is a stored plan now.
        const std::string name = "taken-repaired";
        project(name);
        consentAndBudget(name);
        (void)planReply("MG4416");  // fills g_plan
        const std::string bad = R"({"mgl":"MG4416 this is not a plan"})";
        const auto refused = run(create(name, mockScript(name, {bad, bad})));
        EXPECT(refused.errCode() == "studio.song.plan" && waits(name).empty(), name + ": a refused plan doesn't wait: " + describe(refused));
        const std::string id = repairInTheStudio(name, status(name).result()["draft"].asString());
        EXPECT(!id.empty() && waits(name) == id, name + ": repaired in the studio");
        expectTakenUp(run(again(name, "generate")), name, id, attempts(name).size());
    }
    {  // Approved in the studio: taken up, and not approved a second time.
        const std::string name = "taken-approved";
        const auto w = waitingSong(name);
        EXPECT(approveInTheStudio(name, w), name + ": approved in the studio");
        expectTakenUp(run(again(name, "generate")), name, w.id, 1);
    }
    {  // The song has got notes by an AI (MG-4378): the song can't be made there, but the paid plan can be had as a file.
        const std::string name = "taken-ai-notes";
        const auto w = waitingSong(name);
        auto svc = WorkspaceService::open(*g_projects[name].inner);
        EXPECT(svc.ok() && chartproj::importChart(svc.value(), w.draft, slurp(g_root / "tests/fixtures/chart/industrial-035.mgchart"), mg::chart::Dialect::Industrial,
                                                  "claude-test-writer", Actor::user())
                               .ok(),
               name + ": the draft holds notes that an AI wrote");
        const auto song = run(again(name, "generate"));
        EXPECT(song.errCode() == chartproj::kProtectedCode && says(song, "--until review --plan-out FILE --resume") && waits(name) == w.id,
               name + ": refused, and the way to the plan is named: " + describe(song));
        const std::string file = mg::pathToUtf8(g_work / "waiting.mgl");
        const auto plan = run(again(name, "review", {"--plan-out", file, "--overwrite", "--provider", mockScript(name, {otherPlan()})}));
        expectTakenUp(plan, name, w.id, 1);
        EXPECT(!slurp(mg::pathFromUtf8(file)).empty(), name + ": the plan is in the file");
    }
}

// core.mg4416.second_payment: FR-005, FR-006, FR-007.
void secondPaymentMode() {
    {  // [planted: today's second request -> 2 attempts] [planted: the ID isn't compared]
        const std::string name = "second";
        const auto w = waitingSong(name);
        const std::string before = draftsOf(name, w.draft);
        const std::vector<std::string> ask{"--provider", mockScript(name + "-ask", {otherPlan()})};
        const auto with = [&](std::vector<std::string> more) {
            more.insert(more.end(), ask.begin(), ask.end());
            return run(again(name, "plan", more));
        };
        const auto blind = with({"--abandon-uncertain"});
        const std::string text = blind.env["error"]["message"].asString();
        EXPECT(blind.code == 7 && blind.errCode() == "studio.song.plan_stored" && blind.result()["attempt"].asString() == w.id, name + ": refused: " + describe(blind));
        EXPECT(text.find("--resume alone") != std::string::npos && text.find("--resume alone") < text.find("--abandon-stored-plan " + w.id) &&
                   text.find("costs again") != std::string::npos,
               name + ": the free way first, then the one that costs: " + text);
        const auto wrong = with({"--abandon-stored-plan", "evt_other"});
        EXPECT(wrong.code == 7 && wrong.errCode() == "studio.song.plan_stored" && says(wrong, "the one that waits is " + w.id), name + ": another ID: " + describe(wrong));
        EXPECT(attempts(name).size() == 1 && draftsOf(name, w.draft) == before, name + ": 0 requests and the song unchanged");

        const auto paid = with({"--abandon-stored-plan", w.id});
        EXPECT(paid.code == 0 && paid.result()["calls"].asInt() == 1 && attempts(name).size() == 2, name + ": one new request: " + describe(paid));
        const std::string line = "the stored paid plan of request " + w.id + " is not used: a new request follows, which is booked and paid again. The stored plan stays in the song\n";
        EXPECT(paid.err.find(line) != std::string::npos && blind.err.find(line) == std::string::npos, name + ": said on standard error, also with --json: " + paid.err);
        EXPECT(lists(paid.result()["abandoned"], w.id) && paid.result()["plan"]["attempt"].asString() != w.id && waits(name).empty(),
               name + ": the first plan is listed as given up: " + paid.out);
        const auto late = with({"--abandon-stored-plan", w.id});
        EXPECT(late.code == 7 && says(late, "no stored plan waits in this song") && attempts(name).size() == 2, name + ": it waits no more: " + describe(late));
    }
    {  // Without a provider: the built-in planner, free and named as such.
        const std::string name = "second-offline";
        const auto w = waitingSong(name);
        const auto r = run(again(name, "plan", {"--abandon-stored-plan", w.id}));
        EXPECT(r.code == 0 && r.result()["calls"].asInt() == 0 && r.result()["plan"]["source"].asString() == "offline_fallback" && lists(r.result()["abandoned"], w.id),
               name + ": the built-in planner: " + describe(r));
    }
    {  // No flow at all.
        const std::string name = "second-none";
        project(name);
        const auto r = run(again(name, "plan", {"--abandon-stored-plan", "evt_other"}));
        EXPECT(r.code == 7 && says(r, "no stored plan waits in this song; nothing was sent") && status(name).result()["step"].asString().empty(),
               name + ": refused, and no flow is started: " + describe(r));
    }
    // The new request brings no plan: the first one goes on waiting and is taken up. [planted: the first plan is forgotten]
    struct NoPlan {
        const char* name;
        const char* fault;
        const char* told;
    };
    for (const NoPlan& c : {NoPlan{"budget", "", "failed"}, NoPlan{"prose", "", "failed"}, NoPlan{"refused", "", "refused"},
                            NoPlan{"uncertain", "uncertain_delivery", "its outcome is unknown"}}) {
        const std::string name = std::string("second-") + c.name;
        if (std::string(c.name) == "budget") g_maxRequests = "1";  // the request of the waiting plan is the only one: no request is left
        const auto w = waitingSong(name);
        g_maxRequests = "10";
        const std::string answer = std::string(c.name) == "prose"     ? std::string("a song in words")
                                   : std::string(c.name) == "refused" ? std::string(R"({"mgl":"MG4416 this is not a plan"})")
                                                                      : otherPlan();
        const auto asked = run(again(name, "plan", {"--abandon-stored-plan", w.id, "--provider", mockScript(name + "-ask", {answer, answer}, {}, c.fault)}));
        EXPECT(asked.code != 0, name + ": the new request brings no plan: " + describe(asked));
        const std::size_t booked = attempts(name).size();
        EXPECT(waits(name) == w.id, name + ": the first plan waits again: " + status(name).out);
        const auto r = run(again(name, "plan"));
        expectTakenUp(r, name, w.id, booked);
        EXPECT(warned(r, std::string("brought no plan (") + c.told + ") and was not resent"), name + ": the newer request is named: " + r.env["warnings"].dump());
        EXPECT(r.result()["abandoned"].size() == 1 && !lists(r.result()["abandoned"], w.id), name + ": only the newer request is given up: " + r.result()["abandoned"].dump());
    }
}

// Changes the stored bytes of the plan's text or of its parts, as a damaged disk does.
bool damage(const std::string& name, const std::string& id, bool parts) {
    auto svc = WorkspaceService::open(*g_projects[name].inner);
    if (!svc.ok()) return false;
    auto v = mg::orch::SongSessionPlanner(svc.value()).attempt(id);
    if (!v.ok() || !v.value()) return false;
    return g_projects[name].inner->corruptBlobForTest(parts ? v.value()->provenance.draftHash : v.value()->provenance.mglHash, "MGL 1\n");
}

// core.mg4416.damaged_plan: FR-003, FR-004.
void damagedPlanMode() {
    for (const bool parts : {false, true}) {  // [planted: no check for damage -> a song from a broken plan]
        const std::string name = parts ? "damaged-parts" : "damaged-text";
        const auto w = waitingSong(name);
        EXPECT(damage(name, w.id, parts), name + ": damaged");
        const auto s = status(name);
        EXPECT(s.result()["waiting_plan"]["attempt"].asString() == w.id && !s.result()["waiting_plan"]["readable"].asBool(true) &&
                   s.result()["note"].asString().find("The stored plan of request " + w.id + " can't be read.") != std::string::npos,
               name + ": song status: " + s.out);
        const auto r = run(again(name, "generate"));
        EXPECT(r.code == 7 && r.errCode() == "studio.song.uncertain" && says(r, "the stored plan of request " + w.id + " can't be used: " + (parts ? "its parts are" : "its text is")) && says(r, "nothing was sent") &&
                   says(r, "Use a copy of the song that still holds it") && says(r, "--abandon-uncertain"),
               name + ": refused with the ways on: " + describe(r));
        EXPECT(attempts(name).size() == 1, name + ": nothing was sent");
        const auto paid = run(again(name, "plan", {"--abandon-uncertain", "--provider", mockScript(name + "-ask", {otherPlan()})}));
        EXPECT(paid.code == 0 && attempts(name).size() == 2 && lists(paid.result()["abandoned"], w.id) &&
                   paid.err.find("the stored paid plan of request " + w.id + " is not used") != std::string::npos,
               name + ": asked again on the person's word: " + describe(paid));
    }
    {  // Two stored plans; the newer one is damaged: the first one is used and the damaged one named.
        const std::string name = "damaged-newer";
        const auto w = waitingSong(name);
        FaultStore& store = *g_projects[name].store;
        std::string newer;
        for (int n = 1; n < 200 && newer.empty(); ++n) {  // the first failing write that leaves the newer plan behind
            store.fault = Fault::FailFrom;
            store.at = store.writes + n;
            const auto r = run(again(name, "plan", {"--abandon-stored-plan", w.id, "--provider", mockScript(name + "-ask", {otherPlan()})}));
            store.fault = Fault::None;
            if (r.code == 0 || attempts(name).size() > 8) break;
            if (const std::string id = waits(name); id != w.id) newer = id;
        }
        EXPECT(!newer.empty() && damage(name, newer, false) && waits(name) == w.id, name + ": the newer plan waits, then it is damaged and the first one waits");
        const std::size_t booked = attempts(name).size();
        const auto r = run(again(name, "plan"));
        expectTakenUp(r, name, w.id, booked);
        EXPECT(warned(r, "the newer request " + newer + " brought no plan (its plan can't be read) and was not resent"), name + ": the damaged one is named: " + r.env["warnings"].dump());
    }
    {  // Today's words where no plan was stored. [planted: every outcome counts as a waiting plan]
        const std::string name = "damaged-none";
        project(name);
        consentAndBudget(name);
        (void)run(create(name, mockScript(name, {otherPlan()}, {}, "uncertain_delivery")));
        EXPECT(waits(name).empty(), name + ": an unknown outcome is no plan");
        const auto r = run(again(name, "plan"));
        EXPECT(r.code == 7 && r.errCode() == "studio.song.uncertain" &&
                   says(r, "was recorded but its outcome is unknown; nothing was resent. Add --abandon-uncertain to record it as abandoned and ask again"),
               name + ": word for word as before: " + describe(r));
        bool refusedSeen = false;
        const std::string bad = R"({"mgl":"MG4416 this is not a plan"})";
        for (int n = 1; n <= 60 && !refusedSeen; ++n) {  // the refusal is stored and the flow can't record it
            const std::string one = "damaged-refused-" + std::to_string(n);
            FaultStore& store = project(one);
            consentAndBudget(one);
            store.fault = Fault::FailFrom;
            store.at = store.writes + n;
            (void)run(create(one, mockScript(one, {bad, bad})));
            store.fault = Fault::None;
            const std::size_t booked = attempts(one).size();
            const auto rerun = run(again(one, "plan"));
            if (!says(rerun, "was answered with a plan that was refused, and this song flow could not record that; nothing was resent.")) continue;
            refusedSeen = true;
            EXPECT(rerun.code == 7 && rerun.errCode() == "studio.song.uncertain" && waits(one).empty() && attempts(one).size() == booked, one + ": refused as before: " + describe(rerun));
        }
        EXPECT(refusedSeen, "a refusal that the flow couldn't record is told as before");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4363_paid_answer_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: mg4363_paid_answer_check <throw|sweep|out|prose|stdout|takenup|second|damaged> <repo root> <work dir>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string mode = argv[1];
    g_root = mg::pathFromUtf8(argv[2]);
    g_work = mg::pathFromUtf8(argv[3]) / mode;
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    if (mode == "throw") {
        throwMode();
        keptDraftCase();
    } else if (mode == "sweep") {
        sweepMode();
    } else if (mode == "out") {
        outMode();
    } else if (mode == "prose") {
        proseMode();
    } else if (mode == "stdout") {
        stdoutMode();
    } else if (mode == "takenup") {
        takenUpMode();
    } else if (mode == "second") {
        secondPaymentMode();
    } else if (mode == "damaged") {
        damagedPlanMode();
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("mg4363_paid_answer_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("mg4363_paid_answer_check: OK\n");
    return 0;
}
