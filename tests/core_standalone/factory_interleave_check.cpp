// MG-3690 Qt-free check: interleaved, order-seeded factory runs over a planted route (no program is started, no model
// is called, no connection is opened). Cases: plan refusals; the same seed gives a byte-identical order in fresh
// folders and another seed another order; sends follow the positions across runs; every record carries its order
// stamp; both envelopes pin the order hash and pass the check; progress.tsv lines; a cap then a resume sends every
// position once in order; a changed seed in the same folder is refused with nothing sent; a missing consent halts at its
// position. Amendment 001: study pins on interleaved runs, factory.purpose_changed, and an explicit order (followed
// exactly; malformed files refused; another order in the same folder refused).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <optional>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) { return Json::parse(readFile(p)).value(); }

std::vector<Cell> pool(const std::string& run, int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "run " + run + " funk song " + std::to_string(i), 100 + i});
    return v;
}

// Every send, in order: "run:cell" from the request text.
struct Log {
    std::mutex m;
    std::vector<std::string> sends;
    std::map<std::string, std::string> keyByText;
    std::function<std::optional<SendOutcome>(const std::string& key)> answer;  // MG-4047: a planted outcome
};
class LogSender : public RouteSender {
public:
    explicit LogSender(Log& l) : l_(l) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        {
            std::lock_guard<std::mutex> g(l_.m);
            l_.sends.push_back(l_.keyByText.at(req.turns.front().text));
            if (l_.answer)
                if (auto planted = l_.answer(l_.sends.back())) return *planted;
        }
        SendOutcome o;
        o.response.ok = true;
        o.response.text = "SONG \"x\"\n";
        o.response.isMock = true;
        return o;
    }

private:
    Log& l_;
};
class LogRoute : public Route {
public:
    LogRoute(Log& l, bool subscription) : l_(l), sub_(subscription) {}
    std::string name() const override { return sub_ ? "cli" : "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return sub_; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<LogSender>(l_); }

private:
    Log& l_;
    bool sub_;
};

Arm mockArm(const fs::path& dir, const std::string& model) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json(model)}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

// Run folders are relative to the plan file's folder (root/tag), so plans in fresh folders have the same bytes.
Json planJson(std::int64_t seed, const std::string& tag = "") {
    (void)tag;
    return Json(JsonObject{{"schema", Json(kInterleaveSchema)}, {"order_seed", Json(seed)},
                           {"runs", Json(JsonArray{Json(JsonObject{{"name", Json("A")}, {"arm", Json("a.json")}, {"pool", Json("a.pool")}, {"run", Json("runA")}}),
                                                   Json(JsonObject{{"name", Json("B")}, {"arm", Json("b.json")}, {"pool", Json("b.pool")}, {"run", Json("runB")}})})}});
}

struct Fixture {
    fs::path root;
    Arm armA, armB;
    Log log;
    bool subscriptionB = false;
    RunLoader loader() {
        return [this](const InterleaveRun& r) -> Result<LoadedRun> {
            LoadedRun l;
            l.arm = r.name == "A" ? armA : armB;
            l.cells = pool(r.name, 3);
            l.poolSha256 = sha256Hex("pool " + r.name);
            for (const auto& c : l.cells) log.keyByText[cellRequestText(c).value()] = r.name + ":" + std::to_string(c.number);
            return l;
        };
    }
    RouteResolver resolver() {
        return [this](const Arm& a, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new LogRoute(log, subscriptionB && a.label == armB.label));
        };
    }
    Result<InterleaveResult> go(std::int64_t seed, const std::string& tag, bool dry = false, std::optional<int> cap = std::nullopt,
                                const std::function<void(InterleaveOptions&)>& more = {}) {
        auto plan = parseInterleave(planJson(seed), root / tag, sha256Hex(planJson(seed).dump()));
        if (!plan.ok()) return Result<InterleaveResult>(plan.error());
        InterleaveOptions o;
        o.outDir = root / tag / "il";
        o.dryRun = dry;
        o.capCells = cap;
        o.base.clock = [] { return std::int64_t{1800000000}; };
        if (more) more(o);
        return runInterleave(plan.value(), loader(), resolver(), o);
    }
};

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += x + " ";
    return s;
}
std::vector<std::string> orderKeys(const fs::path& orderFile) {
    std::vector<std::string> v;
    const Json doc = readJson(orderFile);  // kept alive for the loop
    for (const auto& p : doc["positions"].asArray()) v.push_back(p["run"].asString() + ":" + std::to_string(p["cell"].asInt()));
    return v;
}

}  // namespace

MG_TEST_MAIN(factory_interleave_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_interleave_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    Fixture f;
    f.root = root;
    f.armA = mockArm(root / "a", "model-a");
    f.armB = mockArm(root / "b", "model-b");

    // --- plan refusals
    {
        auto refusedWith = [&](Json j) {
            auto r = parseInterleave(j, root, "x");
            return !r.ok() && r.error().code == "factory.interleave";
        };
        Json one = planJson(1, "t");
        one["runs"].mutArray().pop_back();
        check(refusedWith(one), "one run is refused");
        Json many = planJson(1, "t");
        for (int i = 0; i < 15; ++i) {
            Json r = many["runs"].asArray()[0];
            r["name"] = Json("R" + std::to_string(i));
            r["run"] = Json("t/r" + std::to_string(i));
            many["runs"].push(r);
        }
        check(refusedWith(many), "17 runs are refused");
        Json dupName = planJson(1, "t");
        dupName["runs"].mutArray()[1]["name"] = Json("A");
        check(refusedWith(dupName), "two runs with one name are refused");
        Json dupDir = planJson(1, "t");
        dupDir["runs"].mutArray()[1]["run"] = Json("runA");
        check(refusedWith(dupDir), "two runs with one folder are refused");
        Json extra = planJson(1, "t");
        extra["pilot"] = Json(2);
        check(refusedWith(extra), "an unknown field is refused");
        Json noSeed = planJson(1, "t");
        noSeed.mutObject().erase("order_seed");
        check(refusedWith(noSeed), "a missing seed is refused");
        Json neg = planJson(-1, "t");
        check(refusedWith(neg), "a negative seed is refused");
        check(parseInterleave(planJson(1, "t"), root, "x").ok(), "a valid plan is read");
    }

    // --- the order: pure and seeded
    {
        std::vector<std::pair<int, int>> pairs;
        for (int r = 0; r < 2; ++r)
            for (int c = 1; c <= 3; ++c) pairs.emplace_back(r, c);
        auto a = makeOrder(7, pairs), b = makeOrder(7, pairs), c = makeOrder(8, pairs);
        auto same = [](const std::vector<OrderPosition>& x, const std::vector<OrderPosition>& y) {
            if (x.size() != y.size()) return false;
            for (std::size_t i = 0; i < x.size(); ++i)
                if (x[i].position != y[i].position || x[i].run != y[i].run || x[i].cell != y[i].cell) return false;
            return true;
        };
        check(same(a, b) && !same(a, c), "makeOrder: same seed same order, another seed another order");
        check(a.size() == 6 && a.front().position == 1 && a.back().position == 6, "positions run 1..N");

        auto d1 = f.go(7, "dry1", true), d2 = f.go(7, "dry2", true), d3 = f.go(8, "dry3", true);
        check(d1.ok() && d2.ok() && d3.ok() && d1.value().state == "planned", "dry runs plan");
        check(f.log.sends.empty(), "a dry run sends nothing");
        check(readFile(root / "dry1/il/order.json") == readFile(root / "dry2/il/order.json"),
              "the same seed gives a byte-identical order.json in fresh folders");
        check(orderKeys(root / "dry1/il/order.json") != orderKeys(root / "dry3/il/order.json"),
              "another seed gives another order: " + joined(orderKeys(root / "dry1/il/order.json")) + "| " + joined(orderKeys(root / "dry3/il/order.json")));
        const Json pinA = readJson(root / "dry1/runA/run.json")["interleave"];
        check(pinA["order_sha256"].asString() == d1.value().orderSha256 && pinA["order_seed"].asInt() == 7 && pinA["positions"].size() == 3,
              "each run.json pins the seed, the order hash and its cells' positions");
        check(d1.value().plans.size() == 2 && std::get<2>(d1.value().plans[0]) == planSha256(readJson(root / "dry1/runA/run.json")),
              "the printed plan sha256 is the run's consent hash (it covers the pin)");
    }

    // --- send in order, stamps, envelopes, progress; cap then resume
    {
        auto capped = f.go(11, "go", false, 2);
        check(capped.ok() && capped.value().exitCode == 4 && capped.value().code == "factory.cap" && capped.value().sends == 2,
              "a cap of 2 pauses after 2 sends");
        auto resumed = f.go(11, "go");
        check(resumed.ok() && resumed.value().exitCode == 0 && resumed.value().state == "done" && resumed.value().handled == 6,
              "the resume finishes every position");
        const auto order = orderKeys(root / "go/il/order.json");
        check(f.log.sends == order, "sends across the cap and the resume follow the positions exactly once: sent " + joined(f.log.sends) +
                                        "order " + joined(order));
        bool stamps = true;
        const Json goOrder = readJson(root / "go/il/order.json");
        for (const auto& p : goOrder["positions"].asArray()) {
            const std::string run = p["run"].asString();
            char cell[8];
            std::snprintf(cell, sizeof cell, "%03d", static_cast<int>(p["cell"].asInt()));
            const Json rec = readJson(root / "go" / ("run" + run) / "cells" / cell / "attempt-1" / "record.json");
            stamps = stamps && rec["order"]["position"].asInt() == p["position"].asInt() && rec["order"]["seed"].asInt() == 11 &&
                     rec["order"]["order_sha256"].asString() == resumed.value().orderSha256;
        }
        check(stamps, "every record carries its position, the seed and the order hash");
        for (const char* r : {"runA", "runB"}) {
            auto e = envelope::readEnvelope(root / "go" / r / "envelope.json");
            check(e.ok() && envelope::checkEnvelope(e.value()).empty() &&
                      e.value()["parameters"]["order_sha256"].asString() == resumed.value().orderSha256 &&
                      e.value()["parameters"]["order_seed"].asInt() == 11,
                  std::string("the envelope of ") + r + " pins the order and passes the check");
        }
        const std::string progress = readFile(root / "go/il/progress.tsv");
        std::size_t lines = 0;
        for (char c : progress) lines += c == '\n';
        check(lines == 6 && progress.rfind("1\t", 0) == 0 && progress.find("\treplied\t") != std::string::npos,
              "progress.tsv has one line per sent position, in order");

        const std::size_t before = f.log.sends.size();
        auto changed = f.go(12, "go");
        check(!changed.ok() && changed.error().code == "factory.order_changed" && f.log.sends.size() == before,
              "a changed seed in the same folder is refused and sends nothing");
        auto again = f.go(11, "go");
        check(again.ok() && again.value().sends == 0 && again.value().exitCode == 0, "a finished interleave sends nothing again");
    }

    // --- MG-4047: a model's own limit stops the arms of that model only; a session limit holds every run of the interleave
    {
        const Arm keepA = f.armA, keepB = f.armB;
        f.armA = mockArm(root / "opus", "claude-opus-5-5");
        f.armB = mockArm(root / "sonnet", "claude-sonnet-5");
        auto limited = [](const std::string& kind, std::int64_t resetsAt) {
            SendOutcome o;
            o.response.failure = makeFailure(FailureKind::SpendLimit, "cli." + kind + "_limit", "planted " + kind + " limit");
            CliLimit l;
            l.kind = kind;
            l.source = "text";
            l.model = kind == "model" ? "opus" : "";
            l.resetsAt = resetsAt;
            o.limit = cliLimitJson(l);
            return o;
        };
        f.log.sends.clear();
        f.log.answer = [&](const std::string& key) { return key[0] == 'A' ? std::optional<SendOutcome>(limited("model", 0)) : std::nullopt; };
        auto r = f.go(21, "model-limit");
        int a = 0, b = 0;
        for (const auto& s : f.log.sends) (s[0] == 'A' ? a : b)++;
        check(r.ok() && r.value().code == "factory.model_limit" && r.value().state == "stopped" && r.value().exitCode == 5 && a == 1 && b == 3 &&
                  r.value().message.find("opus") != std::string::npos,
              "one Opus cell meets the limit, no other Opus cell starts, all Sonnet cells go on: " + joined(f.log.sends));
        f.log.sends.clear();
        f.log.answer = [&](const std::string& key) { return key[0] == 'B' ? std::optional<SendOutcome>(limited("model", 0)) : std::nullopt; };
        auto other = f.go(24, "model-limit-other");
        const auto sentB = std::count_if(f.log.sends.begin(), f.log.sends.end(), [](const std::string& s) { return s[0] == 'B'; });
        check(other.ok() && other.value().code == "factory.model_limit" && sentB == 1,
              "a Sonnet cell meets the Opus limit: no other Sonnet cell starts: " + joined(f.log.sends));
        f.log.sends.clear();
        f.log.answer = [&](const std::string&) {
            SendOutcome o = limited("model", 0);
            o.streamUnsaved = true;
            return std::optional<SendOutcome>(o);
        };
        auto full = f.go(25, "model-limit-unsaved");
        check(full.ok() && full.value().code == "factory.reply_unsaved" && full.value().exitCode == 5 && f.log.sends.size() == 1,
              "a failed save beside a model limit stops every arm");
        f.log.sends.clear();
        f.log.answer = [&](const std::string&) { return std::optional<SendOutcome>(limited("session", 1800003600)); };
        auto s1 = f.go(22, "session-limit");
        const std::size_t first = f.log.sends.size();
        f.log.answer = nullptr;
        auto s2 = f.go(22, "session-limit");
        check(s1.ok() && s1.value().code == "factory.session_limit" && s1.value().exitCode == 4 && first == 1 && s2.ok() &&
                  s2.value().code == "factory.session_limit" && f.log.sends.size() == 1,
              "a session limit holds both runs until its reset");
        f.log.sends.clear();
        f.log.answer = [&](const std::string&) {
            SendOutcome o;
            o.response.failure = makeFailure(FailureKind::ServerError, "cli.error_result", "planted");
            o.errorKey = "k";
            return std::optional<SendOutcome>(o);
        };
        auto twice = f.go(23, "repeated-error");
        check(twice.ok() && twice.value().code == "factory.repeated_error" && twice.value().exitCode == 5 && f.log.sends.size() == 2,
              "the same unknown error in two positions in a row stops the interleave");
        f.log.sends.assign(1, "");
        f.log.answer = nullptr;
        auto s3 = f.go(22, "session-limit", false, std::nullopt, [](InterleaveOptions& o) { o.base.clock = [] { return std::int64_t{1800003600}; }; });
        check(s3.ok() && f.log.sends.size() == 6 && s3.value().state == "incomplete" && s3.value().exitCode == 3,
              "after the reset the other five go on; the refused cell stays open");
        // MG-4047 FR-017: a temporary server limit pauses the interleave; the words of our own message stop nothing.
        f.log.sends.clear();
        f.log.answer = [&](const std::string&) {
            SendOutcome o;
            o.response.failure = makeFailure(FailureKind::RateLimited, "cli.rate_limited",
                                             "the server is limiting requests for now; the login's own limit was not reached");
            return std::optional<SendOutcome>(o);
        };
        auto throttled = f.go(26, "throttle");
        check(throttled.ok() && throttled.value().code == "factory.rate_limited" && throttled.value().exitCode == 4 && f.log.sends.size() == 1,
              "a throttle pauses the interleave (exit 4), not a spend stop: " + (throttled.ok() ? throttled.value().code : std::string()));
        // MG-5006: a wrong login, another model or an unknown failure in one position stops every run of the interleave.
        for (const auto& [code, runCode] : std::vector<std::pair<std::string, std::string>>{{"cli.api_key_source", "factory.api_key_source"},
                                            {"cli.model_swap", "factory.model_swap"}, {"cli.not_known_here", "factory.unknown_failure"}}) {
            f.log.sends.clear();
            f.log.answer = [&, c = code](const std::string&) {
                SendOutcome o;
                o.response.failure = makeFailure(FailureKind::PolicyRefused, c, "planted reason");
                return std::optional<SendOutcome>(o);
            };
            auto fault = f.go(28, "fault-" + code);
            check(fault.ok() && fault.value().code == runCode && fault.value().state == "stopped" && fault.value().exitCode == 5 && f.log.sends.size() == 1,
                  "MG-5006: " + code + " stops the whole interleave: " + joined(f.log.sends) + (fault.ok() ? fault.value().code : fault.error().code));
        }
        // MG-5006: the program ended between such an answer and the stop. The fault is in the run of a later position: it is told before the
        // first position is sent.
        {
            f.log.answer = nullptr;
            f.log.sends.clear();
            (void)f.go(28, "fault-kept", true);
            const auto keys = orderKeys(root / "fault-kept" / "il" / "order.json");
            const std::string second = !keys.empty() && keys.front().rfind("A:", 0) == 0 ? "B" : "A";
            const fs::path attempt = root / "fault-kept" / ("run" + second) / "cells" / "003" / "attempt-1";
            writeFile(attempt / "record.json", Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("sending")}, {"started_at", Json(std::int64_t{1799999900})},
                                                               {"request_sha256", readJson(attempt.parent_path().parent_path().parent_path() / "run.json")["cells"].asArray()[2]["request_sha256"]}}).dump());
            writeFile(attempt / "stream.jsonl", R"({"type":"system","subtype":"init","session_id":"s","model":"m","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"ANTHROPIC_API_KEY"})" "\n");
            writeFile(root / "fault-kept" / ("run" + second) / "events.log", "2027-01-15T07:58:20Z\tstart\t3\t1\tsending\t\n");  // written before each send (MG-4833)
            auto stopped = f.go(28, "fault-kept");
            check(stopped.ok() && stopped.value().code == "factory.api_key_source" && stopped.value().exitCode == 5 && f.log.sends.empty() &&
                      stopped.value().message.find("run " + second + ": Song 3: ") == 0,
                  "MG-5006: a stored fault of another run stops the interleave before its first send: " + joined(f.log.sends) +
                      (stopped.ok() ? stopped.value().code + " " + stopped.value().message : stopped.error().code + " " + stopped.error().message));
            auto after = f.go(28, "fault-kept");
            check(after.ok() && f.log.sends.size() == 5 && after.value().state == "incomplete", "MG-5006: started again, the five other songs are sent: " + joined(f.log.sends) +
                      (after.ok() ? after.value().code + " " + after.value().message : after.error().code + " " + after.error().message));
        }
        // MG-4119: a safety stop in one position stops nothing; every other position is sent.
        f.log.sends.clear();
        const std::string stopStream =
            R"({"type":"system","subtype":"init","session_id":"s","model":"claude-opus-5-5","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none"})" "\n"
            R"({"type":"assistant","message":{"id":"a","model":"claude-opus-5-5","content":[{"type":"thinking","thinking":""}]}})" "\n"
            R"({"type":"user","isSynthetic":true,"refusal_retry":true,"message":{"role":"user","content":[]}})" "\n"
            R"({"type":"assistant","message":{"id":"z","model":"<synthetic>","content":[{"type":"text","text":"API Error: invented"}],"stop_reason":"refusal"}})" "\n"
            R"({"type":"result","subtype":"success","is_error":true,"stop_reason":"refusal","num_turns":2,"result":"API Error: invented"})" "\n";
        f.log.answer = [&](const std::string&) {
            CliExpectations e;
            e.model = "claude-opus-5-5";
            SendOutcome o;
            o.response = parseCliStream(stopStream, e, true).response;
            o.rawStream = stopStream;
            return std::optional<SendOutcome>(o);
        };
        auto stops = f.go(27, "safety-stop");
        // held cells stay open in an interleave (incomplete, exit 3, as for any held cell); nothing stops or pauses
        check(stops.ok() && stops.value().state == "incomplete" && stops.value().exitCode == 3 && f.log.sends.size() == 6, "safety stops in every position halt nothing: " + joined(f.log.sends) + " " +
                  (stops.ok() ? stops.value().code + " " + stops.value().state : stops.error().code));
        f.log.sends.clear();
        (void)f.go(27, "safety-stop");
        check(f.log.sends.empty(), "an interleave does not send a safety-stopped cell again");
        f.log.answer = nullptr;
        f.armA = keepA;
        f.armB = keepB;
    }

    // --- a missing consent halts at the run's first position
    {
        f.subscriptionB = true;
        f.log.sends.clear();
        auto r = f.go(5, "consent");
        const auto order = orderKeys(root / "consent/il/order.json");
        std::size_t firstB = 0;
        while (firstB < order.size() && order[firstB].rfind("B:", 0) != 0) ++firstB;
        check(!r.ok() && r.error().code == "consent.required", "a run without consent refuses at its position");
        check(f.log.sends == std::vector<std::string>(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(firstB)),
              "positions before it were sent in order, none after it");
        const std::string progress = readFile(root / "consent/il/progress.tsv");
        check(progress.find("\trefused\tconsent.required") != std::string::npos, "progress.tsv names the refusal");
        f.subscriptionB = false;
    }

    // --- amendment 001: study pins and the purpose refusal
    {
        const std::string h1(64, 'a'), h2(64, 'b');
        auto study = [&](InterleaveOptions& o) {
            o.base.purpose = "study";
            o.base.purposeGiven = true;
            o.base.protocolSha256 = h1;
            o.base.pinLockSha256 = h2;
        };
        auto unpinned = f.go(3, "nostudy", true, std::nullopt, [](InterleaveOptions& o) {
            o.base.purpose = "study";
            o.base.purposeGiven = true;
        });
        check(!unpinned.ok() && unpinned.error().code == "study.unpinned" && !fs::exists(root / "nostudy/runA/run.json"),
              "a study interleave without the hashes is refused and writes no run");
        auto s = f.go(3, "study", true, std::nullopt, study);
        bool pinned = s.ok();
        for (const char* r : {"runA", "runB"}) {
            const Json pin = readJson(root / "study" / r / "run.json");
            pinned = pinned && pin["purpose"].asString() == "study" && pin["study"]["protocol_sha256"].asString() == h1 &&
                     pin["study"]["pin_lock_sha256"].asString() == h2 && pin.contains("interleave");
        }
        check(pinned, "a study interleave pins purpose and both hashes in every run.json");
        const std::string before = readFile(root / "study/runA/run.json");
        auto pilot = planRun(f.armA, pool("A", 3), sha256Hex(std::string("pool A")), root / "study/runA", 0, "pilot", kCellsSchema, "", "",
                             Json(), Json(), false, true);
        check(!pilot.ok() && pilot.error().code == "factory.purpose_changed" && readFile(root / "study/runA/run.json") == before,
              "naming another purpose on an interleaved folder is refused and changes nothing");
        auto kept = planRun(f.armA, pool("A", 3), sha256Hex(std::string("pool A")), root / "study/runA");
        check(kept.ok() && kept.value()["purpose"].asString() == "study", "without --purpose the planned study purpose is kept");
        auto again = f.go(3, "study", true, std::nullopt, study);
        check(again.ok(), "the same study interleave plans again");
        f.log.sends.clear();
        auto sent = f.go(3, "study", false, std::nullopt, [](InterleaveOptions&) {});
        check(sent.ok() && sent.value().state == "done" && f.log.sends.size() == 6, "a later interleave without the options sends the study runs");
        bool env = true;
        for (const char* r : {"runA", "runB"}) {
            auto e = envelope::readEnvelope(root / "study" / r / "envelope.json");
            env = env && e.ok() && envelope::checkEnvelope(e.value()).empty() && e.value()["purpose"].asString() == "study";
        }
        check(env, "both study envelopes pass the check");
    }

    // --- amendment 001: an explicit order
    {
        auto pos = [](int p, const char* run, int cell) {
            return Json(JsonObject{{"position", Json(p)}, {"run", Json(run)}, {"cell", Json(cell)}});
        };
        // back-to-back pairs: cell i of A and B together, B first for cell 2
        const std::vector<std::pair<const char*, int>> wanted{{"A", 1}, {"B", 1}, {"B", 2}, {"A", 2}, {"A", 3}, {"B", 3}};
        auto orderWith = [&](std::vector<std::pair<const char*, int>> list) {
            JsonArray a;
            for (std::size_t i = 0; i < list.size(); ++i) a.push_back(pos(static_cast<int>(i + 1), list[i].first, list[i].second));
            return Json(JsonObject{{"schema", Json(kOrderSchema)}, {"positions", Json(a)}});
        };
        const Json good = orderWith(wanted);
        auto with = [&](Json o) {
            return [o](InterleaveOptions& io) {
                io.order = o;
                io.orderFileSha256 = sha256Hex(o.dump());
            };
        };
        f.log.sends.clear();
        auto r = f.go(4, "explicit", false, std::nullopt, with(good));
        std::vector<std::string> expect;
        for (const auto& [run, cell] : wanted) expect.push_back(std::string(run) + ":" + std::to_string(cell));
        check(r.ok() && r.value().state == "done" && f.log.sends == expect, "the sends follow the explicit order exactly: " + joined(f.log.sends));
        const Json doc = readJson(root / "explicit/il/order.json");
        check(orderKeys(root / "explicit/il/order.json") == expect && doc["order_source"].asString() == "explicit" &&
                  doc["order_file_sha256"].asString() == sha256Hex(good.dump()) &&
                  doc["order_sha256"].asString() == orderSha256(4, doc["positions"]),
              "order.json records the explicit positions, their source and file hash; the order hash keeps its formula");
        const Json rec = readJson(root / "explicit/runB/cells/002/attempt-1/record.json");
        check(rec["order"]["position"].asInt() == 3 && rec["order"]["order_sha256"].asString() == r.value().orderSha256,
              "records carry the explicit position");
        const Json seeded = readJson(root / "dry1/il/order.json");
        check(!seeded.contains("order_source") && !seeded.contains("order_file_sha256"), "a seeded order.json is unchanged (no new fields)");

        const std::size_t before = f.log.sends.size();
        auto other = f.go(4, "explicit", false, std::nullopt, with(orderWith({{"B", 1}, {"A", 1}, {"B", 2}, {"A", 2}, {"A", 3}, {"B", 3}})));
        auto none = f.go(4, "explicit");
        check(!other.ok() && other.error().code == "factory.order_changed" && !none.ok() && none.error().code == "factory.order_changed" &&
                  f.log.sends.size() == before,
              "another order, or none, in the same folder is refused and sends nothing");

        auto refused = [&](const std::string& tag, Json o) {
            auto x = f.go(4, tag, true, std::nullopt, with(o));
            return !x.ok() && x.error().code == "factory.order" && !fs::exists(root / tag / "runA" / "run.json") && !fs::exists(root / tag / "il");
        };
        check(refused("o1", orderWith({{"A", 1}, {"B", 1}, {"B", 2}, {"A", 2}, {"A", 3}})), "a missing pair is refused");
        check(refused("o2", orderWith({{"A", 1}, {"B", 1}, {"B", 2}, {"A", 2}, {"A", 3}, {"A", 3}})), "a duplicate pair is refused");
        check(refused("o3", orderWith({{"A", 1}, {"C", 1}, {"B", 2}, {"A", 2}, {"A", 3}, {"B", 3}})), "an unknown run is refused");
        check(refused("o4", orderWith({{"A", 1}, {"B", 9}, {"B", 2}, {"A", 2}, {"A", 3}, {"B", 3}})), "an unknown cell is refused");
        Json swapped = good;
        JsonArray ps = swapped["positions"].asArray();
        ps[0]["position"] = Json(2);
        ps[1]["position"] = Json(1);
        swapped["positions"] = Json(ps);
        check(refused("o5", swapped), "positions out of order are refused");
        Json extra = good;
        extra["order_seed"] = Json(4);
        check(refused("o6", extra), "an extra key is refused");
    }

    // --- MG-4916: a progress line that can't be written (a folder has its name) is told, and the batch goes on
    {
        fs::create_directories(root / "unwritable/il/progress.tsv");
        std::vector<std::string> told;
        auto r = f.go(11, "unwritable", false, std::nullopt, [&](InterleaveOptions& o) {
            o.base.print = [&told](const std::string& line) { told.push_back(line); };
        });
        const auto missing = std::count_if(told.begin(), told.end(), [](const std::string& l) { return l.find(") is missing in progress.tsv: the line could not be written") != std::string::npos; });
        check(r.ok() && r.value().sends == 6 && missing == 6, "every position is sent and every missing progress line is told");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_interleave_check: OK\n");
    return failures == 0 ? 0 : 1;
}
