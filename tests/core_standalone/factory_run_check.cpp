// MG-3656 Qt-free check: the song factory runner over the scripted mock route and a planted subscription route (no
// program is started, no model is called, no connection is opened). Cases: plan and dry run make no route; jobs bound;
// records before display; PAUSE/STOP; usage reading unknown, stale, five-hour, weekly; consent; spend refusal stops;
// 429 pauses; an interrupted cell is uncertain and never resent; rerun is attempt 2 with the same request; cap; pilot
// and release; frozen bytes; mixed arms refused; join_turns seam kinds, the empty turn and the held seam.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iterator>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>

#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {

// MG-4369: a run and its consent name the same program sum; an empty or "unknown" sum never matches (consent.stale binary).
const std::string kTestProgramSha256(64, 'e');
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);  // kept when the program is ended from outside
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

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    return v;
}

// A planted route: counts senders and sends, tracks in-flight sends, answers from a function of the cell number.
struct Planted {
    std::atomic<int> senders{0}, sends{0}, inFlight{0}, peak{0};
    int delayMs = 20;
    int gather = 0;  // > 0: each send waits (up to 120 s) until this many are in flight, so overlap does not depend on timing
    bool subscription = false;
    std::function<SendOutcome(int cell)> answer;
    std::map<std::string, int> numberByText;
    std::function<void(const fs::path& attemptDir)> onFolder;  // called before the answer
    std::function<std::optional<Error>()> hold;                // MG-4227: why the route can send nothing now
    std::function<void(RouteSender&)> during;                  // MG-4200: called while the send runs
    // MG-4562: called before the start, as the check of the program; then the route asks the runner's last look, as the Claude Code route
    std::function<void(int cell)> beforeStart;
    std::atomic<int> refusedLate{0};
};
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path& dir) override {
        if (p_.beforeStart) {
            p_.beforeStart(p_.numberByText.at(req.turns.front().text));
            if (const auto told = lastLook ? lastLook() : std::nullopt) {
                ++p_.refusedLate;
                SendOutcome no;
                no.response.failure = makeFailure(FailureKind::PolicyRefused, told->code, told->message);
                no.reachedModel = false;
                return no;
            }
        }
        ++p_.sends;
        if (p_.onFolder) p_.onFolder(dir);
        if (p_.during) p_.during(*this);
        const int now = ++p_.inFlight;
        int old = p_.peak.load();
        while (now > old && !p_.peak.compare_exchange_weak(old, now)) {}
        std::this_thread::sleep_for(std::chrono::milliseconds(p_.delayMs));
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(120);
        while (p_.gather > 0 && p_.peak.load() < p_.gather && std::chrono::steady_clock::now() < until)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        SendOutcome o = p_.answer(p_.numberByText.at(req.turns.front().text));
        --p_.inFlight;
        return o;
    }

private:
    Planted& p_;
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Planted& p) : p_(p) {}
    std::string name() const override { return p_.subscription ? "cli" : "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return p_.subscription; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::optional<Error> sendHold() const override { return p_.hold ? p_.hold() : std::nullopt; }
    std::unique_ptr<RouteSender> makeSender() override {
        ++p_.senders;
        return std::make_unique<PlantedSender>(p_);
    }

private:
    Planted& p_;
};

SendOutcome ok(const std::string& text) {
    SendOutcome o;
    o.response.ok = true;
    o.response.text = text;
    o.response.isMock = true;
    return o;
}
SendOutcome failed(FailureKind k, const std::string& code, const std::string& msg) {
    SendOutcome o;
    o.response.failure = makeFailure(k, code, msg);
    return o;
}

Arm mockArm(const fs::path& dir, const std::string& model = "mock-model") {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json(model)}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

// MG-4562: something that happened once; the other side waits for it (bounded, so a fault ends as a red test and never hangs).
class Signal {
public:
    void set() {
        { std::lock_guard<std::mutex> g(m_); on_ = true; }
        cv_.notify_all();
    }
    bool wait() {
        std::unique_lock<std::mutex> lk(m_);
        return cv_.wait_for(lk, std::chrono::seconds(60), [&] { return on_; });
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    bool on_ = false;
};

struct Runner {
    fs::path run;
    Planted planted;
    std::int64_t clock = 1800000000;
    std::vector<std::string> lines;
    std::mutex m;
    std::function<void(const std::string&)> onLine;  // MG-5223: sees each printed line
    Result<RunResult> go(const Arm& arm, const std::vector<Cell>& cells, RunOptions o = {}) {
        for (const auto& c : cells) planted.numberByText[cellRequestText(c).value()] = c.number;
        o.runDir = run;
        if (o.programSha256.empty() || o.programSha256 == "unknown") o.programSha256 = kTestProgramSha256;  // MG-4369 (the default is "unknown")
        if (!o.clock) o.clock = [this] { return clock; };
        o.print = [this](const std::string& l) {
            {
                std::lock_guard<std::mutex> lock(m);
                lines.push_back(l);
            }
            if (onLine) onLine(l);
        };
        RouteResolver r = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(planted));
        };
        return runFactory(arm, cells, "pool-sha", r, o);
    }
};

// --- MG-5223: a stop is seen again after the usage reading, right before a paid song is booked, and no song starts while another
// one's reply has come but its song is not closed. Every case waits for a signal of the other side; a limit of 30 s for one signal
// and of 120 s for one run only ends a broken program, and then the case is red.
int countOf(const std::string& text, const std::string& part) {
    int n = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}
struct StopRig {
    std::string name;
    Runner r;
    Arm arm;
    RunOptions plan, o;
    int songs = 4;
    std::atomic<int> reads{0}, waits{0};
    std::atomic<bool> replyCame{false}, late{false};
    std::atomic<std::int64_t> t{1800000000};
    bool holdSecondReading = true;                             // reading 2 (before song 2) returns only after song 1's reply has come
    std::function<SendOutcome()> firstReply;                   // song 1's reply; unset: a good one
    std::function<std::optional<UsageReading>(int k)> figures;  // reading k; unset: 10% and 20%

    StopRig(const fs::path& root, const std::string& caseName, const Arm& a) : name(caseName), arm(a) {
        arm.usagePointsPerSong = 0.1;  // MG-5323: planned, so that songs go side by side from the start
        r.run = root / ("stop-" + caseName);
        r.planted.subscription = true;
        r.planted.delayMs = 0;
        o.jobs = 2;
        o.closingLineMs = 600000;  // above the 120 s of a run: a job that is not told that a song was closed is seen, not helped on
        o.clock = [this] { return ++t; };
        o.usage = [this]() -> std::optional<UsageReading> {
            const int k = ++reads;
            if (k == 2 && holdSecondReading) signal([this] { return replyCame.load(); });
            return figures ? figures(k) : low();
        };
        o.onStep = [this](const char* step, int cell) {
            if (std::string(step) == "waits") ++waits;
            else if (cell == 1) replyCame = true;
        };
        r.planted.answer = [this](int n) {
            if (n != 1) return good();
            if (holdSecondReading) signal([this] { return reads >= 2; });
            return firstReply ? firstReply() : good();
        };
    }
    static SendOutcome good() { return ok("SONG \"x\"\nEND OF SONG\n"); }
    UsageReading low() { return UsageReading{10.0, 20.0, ++t, "planted"}; }
    // Waits for the other side's signal. Its limit is no way to pass: the case is red then (late).
    void signal(const std::function<bool()>& came) {
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (!came()) {
            if (std::chrono::steady_clock::now() >= until) {
                late = true;
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    // The other job either waits (as it must) or has started one more song (the gap); both end the waiting of a case.
    void waitsOrSends(int sends) {
        signal([this, sends] { return waits > 0 || r.planted.sends >= sends; });
    }
    fs::path attempt(int cell, int n = 1) const { return r.run / "cells" / ("00" + std::to_string(cell)) / ("attempt-" + std::to_string(n)); }
    std::string events() const { return readFile(r.run / "events.log"); }
    void approve() {
        plan.dryRun = true;
        const auto planned = r.go(arm, pool(songs), plan);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-5223 " + name + ": plan and consent");
    }
    Result<RunResult> run() {
        auto going = std::async(std::launch::async, [this] { return r.go(arm, pool(songs), o); });
        if (going.wait_for(std::chrono::seconds(120)) != std::future_status::ready) {  // its threads cannot be ended singly
            std::printf("FAIL MG-5223 %s: the run did not end within 120 s\n", name.c_str());
            std::fflush(stdout);
            std::_Exit(1);
        }
        return going.get();
    }
    // The run ended with this code and exit code after `sends` songs; the next song has no attempt and no start line.
    void ends(const Result<RunResult>& res, const std::string& code, int exitCode, int sends) {
        const std::string got = " (code " + (res.ok() ? res.value().code + ", exit " + std::to_string(res.value().exitCode) : res.error().code) + ", sends " +
                                std::to_string(r.planted.sends.load()) + (late ? ", a signal did not come within 30 s" : "") + ")";
        check(res.ok() && res.value().code == code && res.value().exitCode == exitCode, "MG-5223 " + name + ": the run ends with " + code + got);
        check(!late && r.planted.sends == sends && !fs::exists(attempt(sends + 1)) && countOf(events(), "\tstart\t") == sends,
              "MG-5223 " + name + ": no paid song after the stop, " + std::to_string(sends) + " in all" + got);
    }
    // No stop: every song is sent once.
    void allOnce(const Result<RunResult>& res, const std::string& state = "done") {
        bool once = r.planted.sends == songs;
        for (int n = 1; n <= songs; ++n) once = once && fs::exists(attempt(n)) && !fs::exists(attempt(n, 2)) && countOf(events(), "\tstart\t" + std::to_string(n) + "\t") == 1;
        check(!late && once && res.ok() && res.value().state == state,
              "MG-5223 " + name + ": every song is sent once (state " + (res.ok() ? res.value().state + " " + res.value().code : res.error().code) + ", sends " +
                  std::to_string(r.planted.sends.load()) + (late ? ", a signal did not come within 30 s" : "") + ")");
    }
};
// A folder with a file in it where song 1's record.json is: the record cannot be written again.
void blockRecord(const fs::path& attempt) {
    std::error_code ec;
    fs::remove(attempt / "record.json", ec);
    writeFile(attempt / "record.json" / "in-the-way", "x");
}
Arm aliasArm(const fs::path& root) {
    return parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("opus")}, {"cli_version", Json("2.1.355")}}), root).value();
}

// US1: song 1's reply comes while the job of song 2 reads the usage; song 2 never starts.
void stopFromAnotherReply(const fs::path& root, const Arm& arm) {
    struct Kind {
        const char* name;
        FailureKind kind;
        const char* reply;
        const char* code;
        int exitCode;
    };
    for (const Kind& k : {Kind{"weekly", FailureKind::SpendLimit, "cli.weekly_limit", "factory.weekly_limit", 5},
                          Kind{"credit", FailureKind::SpendLimit, "cli.credit_limit", "factory.credit_limit", 5},
                          Kind{"login", FailureKind::Authentication, "cli.login", "factory.login", 5},
                          Kind{"claude-check", FailureKind::PolicyRefused, "factory.cli_version", "factory.claude_check", 5},
                          Kind{"model-limit", FailureKind::SpendLimit, "cli.model_limit", "factory.model_limit", 5},
                          Kind{"unknown-limit", FailureKind::SpendLimit, "cli.usage_limit", "factory.spend_refusal", 5},
                          Kind{"session", FailureKind::RateLimited, "cli.session_limit", "factory.session_limit", 4},
                          Kind{"network", FailureKind::ServerError, "cli.network", "factory.network", 4},
                          Kind{"overload", FailureKind::Overloaded, "cli.overload", "factory.overload", 4},
                          Kind{"rate-limit", FailureKind::RateLimited, "cli.rate_limited", "factory.rate_limited", 4},
                          Kind{"command-line", FailureKind::PolicyRefused, "factory.argv_mismatch", "factory.argv_mismatch", 4},
                          Kind{"extra-usage", FailureKind::PolicyRefused, "cli.usage.extra_usage", "cli.usage.extra_usage", 5},
                          Kind{"usage-state", FailureKind::PolicyRefused, kUsageStateUnreadableCode, kUsageStateUnreadableCode, 4},
                          Kind{"offline-reply", FailureKind::PolicyRefused, "net.offline", "net.offline", 4},
                          Kind{"local-only-reply", FailureKind::PolicyRefused, "net.local_only", "net.local_only", 4}}) {
        StopRig c(root, k.name, arm);
        c.approve();
        c.firstReply = [&k] { return failed(k.kind, k.reply, std::string("planted ") + k.reply); };
        c.ends(c.run(), k.code, k.exitCode, 1);
    }
    for (const std::string blocked : {"stream.jsonl", "reply.txt"}) {
        StopRig c(root, "unsaved-" + blocked, arm);
        c.approve();
        if (blocked == "stream.jsonl")
            c.firstReply = [] {
                SendOutcome s = StopRig::good();
                StreamFacts facts;
                facts.replies = {StreamReply{"a", "SONG \"x\"\nEND OF SONG\n", "end_turn", 5, false}};
                s.facts = facts;
                s.streamUnsaved = true;
                return s;
            };
        else
            c.r.planted.onFolder = [](const fs::path& dir) {
                if (dir.parent_path().filename() == "001") writeFile(dir / "reply.txt" / "in-the-way", "x");
            };
        c.ends(c.run(), "factory.reply_unsaved", 5, 1);
    }
    // With --wait-for-reset the run waits instead of ending; the case then ends the waiting run with a STOP file.
    struct Wait {
        const char* name;
        const char* reply;
        std::optional<UsageReading> after;
        const char* code;
    };
    for (const Wait& w : {Wait{"wait-weekly", "cli.weekly_limit", UsageReading{10.0, 100.0, 0, "planted"}, "cli.usage.weekly_full"},
                          Wait{"wait-five-hour", "cli.session_limit", UsageReading{96.0, 20.0, 0, "planted"}, "cli.usage.five_hour_pause"},
                          Wait{"wait-no-figures", "cli.weekly_limit", std::nullopt, "factory.usage_unknown"}}) {
        StopRig c(root, w.name, arm);
        c.approve();
        c.o.waitForReset = true;
        c.o.resetTickMs = 1;
        c.firstReply = [&w] { return failed(FailureKind::SpendLimit, w.reply, "planted limit"); };
        c.figures = [&c, &w](int k) -> std::optional<UsageReading> {
            if (k != 3) return c.low();
            auto after = w.after;
            if (after) after->readAt = ++c.t;
            return after;
        };
        c.r.onLine = [&c](const std::string& line) {
            if (line.find("\"waiting\"") != std::string::npos) writeFile(c.r.run / "STOP", "");
        };
        c.ends(c.run(), "factory.stop_file", 5, 1);
        check(c.events().find("\treset_wait\t0\t0\tpaused\t" + std::string(w.code)) != std::string::npos,
              "MG-5223 " + c.name + ": the run waits for " + w.code + " after song 1\n" + c.events());
    }
    // What is found while song 1 is closed, after a good reply or after an error that alone ends nothing.
    {
        StopRig c(root, "record", arm);
        c.approve();
        c.o.onStep = [&c](const char* step, int cell) {
            if (std::string(step) == "waits") ++c.waits;
            else if (cell == 1) {
                blockRecord(c.attempt(1));
                c.replyCame = true;
            }
        };
        c.ends(c.run(), "io.rename", 5, 1);  // the code of the write that failed (factory.io only for failWriteAt)
    }
    {
        StopRig c(root, "unsettled", arm);
        c.approve();
        c.figures = [&c](int k) { return k == 3 ? std::nullopt : std::optional<UsageReading>(c.low()); };
        c.ends(c.run(), "factory.usage_unsettled", 4, 1);
    }
    {
        StopRig c(root, "repeated-error", arm);
        c.approve();
        c.o.lastErrorKey = "k";
        c.firstReply = [] {
            SendOutcome s = failed(FailureKind::ServerError, "cli.error_result", "the CLI reported an error result");
            s.errorKey = "k";
            return s;
        };
        c.ends(c.run(), "factory.repeated_error", 5, 1);
    }
    {
        StopRig c(root, "model-changed", aliasArm(root));
        c.approve();
        writeFile(c.r.run / kModelResolvedFile, Json(JsonObject{{"schema", Json(kModelResolvedSchema)}, {"alias", Json("opus")}, {"model", Json("claude-opus-5-5")},
                                                                {"since", Json()}, {"boundaries", Json(JsonArray{})}}).dump());
        c.firstReply = [] {
            SendOutcome s = StopRig::good();
            s.response.model = "claude-opus-5-6";
            return s;
        };
        c.ends(c.run(), kModelChangedCode, 4, 1);
    }
    {  // two songs at the worst case fit under the cap; song 1's real cost leaves no room for song 2
        StopRig c(root, "money-cap", arm);
        c.plan.caps = usdCaps("2.5", "1").value();
        c.approve();
        c.firstReply = [] {
            SendOutcome s = StopRig::good();
            s.costUsdEq = 2.0;
            return s;
        };
        c.ends(c.run(), "factory.cap_usd", 4, 1);
    }
    {  // the cell cap: song 2 waits for song 1 to be closed and is the last one that may be sent; song 3 never starts
        StopRig c(root, "song-cap", arm);
        c.approve();
        c.o.capCells = 2;
        c.ends(c.run(), "factory.cap", 4, 2);
        check(readJson(c.attempt(2) / "record.json")["state"].asString() == "replied", "MG-5223 song-cap: song 2 is stored");
    }
    {  // songs 1 and 2 are under way; song 2 ends while the usage after song 1's refusal is still being read
        StopRig c(root, "ends-during-reading", arm);
        c.approve();
        c.holdSecondReading = false;
        c.r.planted.gather = 2;
        c.r.planted.answer = [&c](int n) {
            if (n == 1) return failed(FailureKind::SpendLimit, "cli.weekly_limit", "planted weekly");
            if (n == 2) c.signal([&c] { return c.reads >= 3; });
            return StopRig::good();
        };
        c.figures = [&c](int k) {
            if (k == 3) c.waitsOrSends(3);
            return std::optional<UsageReading>(c.low());
        };
        c.ends(c.run(), "factory.weekly_limit", 5, 2);
        check(readJson(c.attempt(2) / "record.json")["state"].asString() == "replied", "MG-5223 " + c.name + ": song 2 was booked before and is stored");
    }
    // The same on a route that reads no usage: song 1 is held right after its reply until the other job waits or sends.
    for (const bool refusedReply : {false, true}) {
        StopRig c(root, refusedReply ? "no-reading-weekly" : "no-reading-record", arm);
        c.approve();
        c.r.planted.subscription = false;
        c.r.planted.gather = 2;
        c.r.planted.answer = [&c, refusedReply](int n) {
            if (n == 1) return refusedReply ? failed(FailureKind::SpendLimit, "cli.weekly_limit", "planted weekly") : StopRig::good();
            if (n == 2) c.signal([&c] { return c.replyCame.load(); });
            return StopRig::good();
        };
        c.o.onStep = [&c, refusedReply](const char* step, int cell) {
            if (std::string(step) == "waits") ++c.waits;
            else if (cell == 1) {
                if (!refusedReply) blockRecord(c.attempt(1));
                c.replyCame = true;
                c.waitsOrSends(3);
            }
        };
        c.ends(c.run(), refusedReply ? "factory.weekly_limit" : "io.rename", 5, 2);
        check(readJson(c.attempt(2) / "record.json")["state"].asString() == "replied", "MG-5223 " + c.name + ": song 2 was booked before and is stored");
    }
}

// US2: what comes during the first usage reading counts until the song is booked.
void stopDuringReading(const fs::path& root, const Arm& arm) {
    const auto changeConsent = [](StopRig& c, const char* key, const char* value) {
        Json consent = readJson(c.r.run / "consent.json");
        consent[key] = Json(value);
        writeFile(c.r.run / "consent.json", consent.dump());
    };
    struct Kind {
        const char* name;
        std::function<void(StopRig&)> comes;
        const char* code;
        int exitCode;
        bool cli = false;
    };
    for (const Kind& k : {Kind{"stop-file", [](StopRig& c) { writeFile(c.r.run / "STOP", ""); }, "factory.stop_file", 5},
                          Kind{"pause-file", [](StopRig& c) { writeFile(c.r.run / "PAUSE", ""); }, "factory.pause_file", 4},
                          Kind{"offline", [](StopRig&) {}, "net.offline", 4}, Kind{"local-only", [](StopRig&) {}, "net.local_only", 4},
                          Kind{"consent-removed", [](StopRig& c) { fs::remove(c.r.run / "consent.json"); }, "consent.stale", 4},
                          Kind{"consent-other-plan", [&](StopRig& c) { changeConsent(c, "plan_sha256", "0000"); }, "consent.stale", 4},
                          Kind{"consent-other-login", [&](StopRig& c) { changeConsent(c, "claude_config_dir", "C:/another/login"); }, "factory.config_dir_changed", 4, true},
                          Kind{"taken-over",
                               [](StopRig& c) {
                                   Json lock = readJson(c.r.run / "runner.lock");
                                   lock["owner"] = Json("another runner");
                                   writeFile(c.r.run / "runner.lock", lock.dump());
                               },
                               "factory.runner_superseded", 5}}) {
        StopRig c(root, k.name, k.cli ? aliasArm(root) : arm);
        std::atomic<bool> came{false};
        const std::string hold = std::string(k.code).rfind("net.", 0) == 0 ? k.code : "";
        c.r.planted.hold = [&came, hold]() -> std::optional<Error> {
            if (hold.empty() || !came) return std::nullopt;
            return Error{hold, "chosen while the usage was read"};
        };
        c.approve();
        c.holdSecondReading = false;  // one job
        c.o.jobs = 1;
        c.figures = [&](int n) {
            if (n == 1) {
                k.comes(c);
                came = true;
            }
            return std::optional<UsageReading>(c.low());
        };
        c.ends(c.run(), k.code, k.exitCode, 0);
    }
    {  // the quiet machine: no stop; the start waits until QUIET is gone
        StopRig c(root, "quiet", arm);
        c.songs = 2;
        c.approve();
        c.holdSecondReading = false;
        c.o.jobs = 1;
        c.o.quietDir = root / "quiet-5223";
        c.o.quietPollMs = 2;
        fs::create_directories(c.o.quietDir);
        c.figures = [&c](int n) {
            if (n == 1) writeFile(c.o.quietDir / "QUIET", "");
            return std::optional<UsageReading>(c.low());
        };
        std::thread remover([&c] {
            c.signal([&c] {
                const std::string log = c.events();
                return log.find("\tquiet_wait\t") != std::string::npos || log.find("\tstart\t") != std::string::npos;
            });
            std::error_code ec;
            fs::remove(c.o.quietDir / "QUIET", ec);
        });
        const auto res = c.run();
        remover.join();
        const std::string log = c.events();
        c.allOnce(res);
        check(log.find("\tquiet_wait\t") < log.find("\tstart\t1\t"), "MG-5223 quiet: song 1 starts only after the wait\n" + log);
    }
    {  // STOP comes while a start waits for song 1 to be closed
        StopRig c(root, "stop-while-waiting", arm);
        c.approve();
        c.o.onStep = [&c](const char* step, int cell) {
            if (std::string(step) == "waits") {
                writeFile(c.r.run / "STOP", "");
                ++c.waits;
            } else if (cell == 1) c.replyCame = true;
        };
        c.figures = [&c](int k) {
            if (k == 3) c.waitsOrSends(2);
            return std::optional<UsageReading>(c.low());
        };
        c.ends(c.run(), "factory.stop_file", 5, 1);
        check(readJson(c.attempt(1) / "record.json")["state"].asString() == "replied", "MG-5223 " + c.name + ": song 1 is stored");
    }
}

// US3: without a stop every song is sent once.
void noStop(const fs::path& root, const Arm& arm) {
    check(RunOptions{}.closingLineMs == 60000 && !RunOptions{}.onStep, "MG-5223: the line about a long wait comes after 60 s; the product hands in no onStep");
    for (const int jobs : {2, 3}) {
        StopRig c(root, "good-" + std::to_string(jobs) + "-jobs", arm);
        c.approve();
        c.o.jobs = jobs;
        c.figures = [&c](int k) {
            if (k == 3) c.waitsOrSends(2);
            return std::optional<UsageReading>(UsageReading{10.0 + k * 0.01, 20.0, ++c.t, "planted"});
        };
        c.allOnce(c.run());
        check(c.waits > 0 && readJson(c.attempt(2) / "record.json")["budget"]["usage_before"]["five_hour_percent"].asDouble() > 10.025,
              "MG-5223 " + c.name + ": song 2 waited for song 1 to be closed, and its usage was read again after that");
        std::lock_guard<std::mutex> lock(c.r.m);
        for (const auto& l : c.r.lines) check(l.find("the reply has come") == std::string::npos, "MG-5223 " + c.name + ": no line for a short wait");
    }
    {
        StopRig c(root, "good-1-job", arm);
        c.approve();
        c.holdSecondReading = false;
        c.o.jobs = 1;
        c.o.closingLineMs = 1;
        c.allOnce(c.run());
        std::lock_guard<std::mutex> lock(c.r.m);
        check(c.waits == 0 && c.r.lines.size() == 4, "MG-5223 " + c.name + ": one job never waits for itself and prints no line about it");
    }
    {  // song 1 is refused at the limit, the run waits for the reset, songs 2 to 4 are sent afterwards
        StopRig c(root, "reset", arm);
        c.approve();
        c.o.waitForReset = true;
        c.o.resetTickMs = 1;
        c.o.resetPollSeconds = 5;
        c.firstReply = [] { return failed(FailureKind::SpendLimit, "cli.weekly_limit", "planted weekly"); };
        c.figures = [&c](int k) { return std::optional<UsageReading>(UsageReading{10.0, k == 3 ? 100.0 : 20.0, ++c.t, "planted"}); };
        c.allOnce(c.run(), "incomplete");
        const std::string log = c.events();
        check(log.find("\treset_resume\t") < log.find("\tstart\t2\t"), "MG-5223 reset: song 2 starts only after the reset\n" + log);
    }
    {  // a usage hold found before the wait is gone at the reading after it: song 2 is sent, not refused
        StopRig c(root, "hold-gone", arm);
        c.approve();
        std::atomic<int> asked{0};
        c.o.usageHold = [&asked]() -> std::optional<Error> {
            if (++asked != 2) return std::nullopt;
            return Error{"cli.usage.extra_usage", "planted hold"};
        };
        c.allOnce(c.run());
        check(readJson(c.attempt(2) / "record.json")["state"].asString() == "replied", "MG-5223 hold-gone: song 2 is sent, not refused");
    }
    {  // the line after a long wait: the usage reading after song 1 returns when the line was printed
        StopRig c(root, "line", arm);
        c.songs = 2;
        c.approve();
        c.o.closingLineMs = 1;
        const std::string line = "cell 1: the reply has come; the next song waits until the usage after it has been read.";
        const auto printed = [&c, &line] {
            std::lock_guard<std::mutex> lock(c.r.m);
            return static_cast<int>(std::count(c.r.lines.begin(), c.r.lines.end(), line));
        };
        c.figures = [&](int k) {
            if (k == 3) {
                c.signal([&] { return printed() > 0; });
                std::this_thread::sleep_for(std::chrono::milliseconds(50));  // room for a second, wrong line; the case passes by the signal
            }
            return std::optional<UsageReading>(c.low());
        };
        c.allOnce(c.run());
        check(printed() == 1, "MG-5223 line: printed once for one wait (" + std::to_string(printed()) + ")");
    }
    {  // on a route that reads no usage the line speaks of the record: song 1 is held after its reply until the line was printed
        StopRig c(root, "line-no-reading", arm);
        c.approve();
        c.r.planted.subscription = false;
        c.r.planted.gather = 2;
        c.o.closingLineMs = 1;
        const std::string line = "cell 1: the reply has come; the next song waits until its record is finished.";
        const auto printed = [&c](const std::string& text) {
            std::lock_guard<std::mutex> lock(c.r.m);
            return static_cast<int>(std::count_if(c.r.lines.begin(), c.r.lines.end(), [&text](const std::string& l) { return l.find(text) != std::string::npos; }));
        };
        c.r.planted.answer = [&c](int n) {
            if (n == 2) c.signal([&c] { return c.replyCame.load(); });
            return StopRig::good();
        };
        c.o.onStep = [&](const char* step, int cell) {
            if (std::string(step) == "waits") ++c.waits;
            else if (cell == 1) {
                c.replyCame = true;
                c.signal([&] { return printed(line) > 0; });
            }
        };
        c.allOnce(c.run());
        check(printed(line) == 1 && printed("until the usage after it") == 0, "MG-5223 " + c.name + ": the line says record, not usage");
    }
}

}  // namespace

MG_TEST_MAIN(factory_run_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const Arm arm = mockArm(root);
    Arm sideBySide = arm;
    sideBySide.usagePointsPerSong = 0.1;  // MG-5323: planned, so that songs go side by side from the start on a route that reads the usage

    // --- MG-5223: the second look right before a paid song starts. First, because noStop ends the program after 120 s when a
    // waiting song is never woken; the cases below would use up CTest's time limit before that.
    noStop(root, arm);
    stopFromAnotherReply(root, arm);
    stopDuringReading(root, arm);
    {  // MG-4816: no private folder for Claude Code: the same for every song, so the batch stops at the first one. Planted fault: 4816-batch-goes-on.
        Runner a;
        a.run = root / "private-folder";
        a.planted.answer = [](int) {
            return failed(FailureKind::Unsupported, "cli.private_folder", "no private folder; nothing was started");
        };
        RunOptions one;
        one.jobs = 1;
        const auto ar = a.go(arm, pool(3), one);
        check(ar.ok() && ar.value().code == "factory.claude_check" && ar.value().state == "stopped" && a.planted.sends == 1,
              "MG-4816: a batch without a private folder stops at its first song (" + (ar.ok() ? ar.value().code : std::string("error")) + ")");
        check(ar.ok() && ar.value().message.find("no private folder") != std::string::npos, "MG-4816: the batch names the reason");
    }
    {  // MG-4816: a code repository above the common place is there for every song too. Planted fault: 4816-repository-goes-on.
        Runner a;
        a.run = root / "in-repository";
        a.planted.answer = [](int) { return failed(FailureKind::PolicyRefused, "cli.cwd_in_repo", "inside a git repository; nothing was started"); };
        RunOptions one;
        one.jobs = 1;
        const auto ar = a.go(arm, pool(3), one);
        check(ar.ok() && ar.value().code == "factory.claude_check" && ar.value().state == "stopped" && a.planted.sends == 1,
              "MG-4816: a batch below a code repository stops at its first song (" + (ar.ok() ? ar.value().code : std::string("error")) + ")");
    }

    // --- arm and pool readers
    {
        check(!parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("ftp")}, {"model", Json("m")}}), root).ok(), "unknown route refused");
        check(!parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("m")}}), root).ok(), "cli arm without cli_version refused");
        Json dup = Json::parse(R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"x","seed":1},{"number":1,"title":"B","brief":"y","seed":2}]})").value();
        auto p = parsePool(dup);
        check(!p.ok() && p.error().code == "factory.pool", "duplicate number refused");
        // MG-3686: a cell may name an anchor (an existing title and optional parent digests); a malformed one is refused.
        const std::string a64(64, 'a');
        auto anchored = parsePool(Json::parse(R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"x","seed":1,"anchor":{"title":"funk 058","chart_sha256":")" + a64 + R"("}}]})").value());
        check(anchored.ok() && anchored.value()[0].anchor["title"].asString() == "funk 058" &&
                  anchored.value()[0].anchor["chart_sha256"].asString() == a64, "an anchor is carried into the cell");
        auto plain = parsePool(Json::parse(R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"x","seed":1}]})").value());
        check(plain.ok() && plain.value()[0].anchor.isNull(), "an unanchored cell has a null anchor");
        for (const char* bad : {R"("anchor":"funk 058")", R"("anchor":{"chart_sha256":"x"})", R"("anchor":{"title":"t","chart_sha256":"ABC"})",
                                R"("anchor":{"title":"t","extra":1})"}) {
            auto r = parsePool(Json::parse(std::string(R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"x","seed":1,)") + bad + "}]}").value());
            check(!r.ok() && r.error().code == "factory.pool", std::string("malformed anchor refused: ") + bad);
        }
        auto brief = parsePool(Json::parse(R"({"schema":"mg.factory.pool/1","briefs":[]})").value());
        auto odd = parsePool(Json::parse(R"({"schema":"mg.factory.x/1","cells":[]})").value());
        check(!brief.ok() && brief.error().code == "factory.pool_schema" && !odd.ok() && odd.error().code == "factory.pool_schema",
              "the core reads mg.factory.cells/1 only; other schemas are refused by name (the CLI converts MG-3653 pools)");
        check(arm.label == mockArm(root).label && arm.label != mockArm(root, "other").label, "label is stable and changes with the model");
        // MG-3912 FR-027: a warning for effort max without the setting, and for no other arm
        Json m(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")}, {"effort", Json("max")}, {"cli_version", Json("2.0")}});
        Json high = m, allowed = m;
        high["effort"] = Json("high");
        allowed["allow_continuation"] = Json(true);
        const std::string w = continuationWarning(parseArm(m, root).value());
        check(w.find("factory.cli_continued") != std::string::npos && w.find("\"allow_continuation\": true") != std::string::npos, "effort max without the setting: warned");
        check(continuationWarning(parseArm(high, root).value()).empty() && continuationWarning(parseArm(allowed, root).value()).empty() && continuationWarning(arm).empty(),
              "another effort, the setting or the mock route: no warning");
    }

    // --- dry run: no route, frozen bytes written, cell 1 shown
    {
        Runner r;
        r.run = root / "dry";
        RunOptions o;
        o.dryRun = true;
        auto res = r.go(arm, pool(3), o);
        check(res.ok() && res.value().state == "planned", "dry run plans");
        check(r.planted.senders == 0 && r.planted.sends == 0, "dry run creates no route and sends nothing");
        check(readFile(r.run / "cells" / "001" / "request.txt") == res.value().cell1Text, "cell 1 bytes are frozen in request.txt");
    }

    // --- MG-3679: the run envelope, and a study needs its protocol and pin-lock hashes
    {
        check(!fs::exists(root / "dry" / "envelope.json"), "a dry run writes no envelope");
        Runner r;
        r.run = root / "envelope";
        r.planted.answer = [](int n) { return n == 2 ? failed(FailureKind::MalformedResponse, "cli.malformed", "no result event") : ok("SONG \"x\"\n"); };
        auto res = r.go(arm, pool(3));
        check(res.ok(), "envelope run ran");
        auto e = envelope::readEnvelope(r.run / "envelope.json");
        check(e.ok() && envelope::checkEnvelope(e.value()).empty(), "every run invocation writes a valid envelope");
        if (e.ok()) {
            const Json& v = e.value();
            check(v["driver"].asString() == "factory" && v["treatment"].asString() == "gen" && v["label"].size() == 9 &&
                      v["label"]["route"].asString() == "mock" && v["label"]["judge_version"].asString() == "none" &&
                      v["label"]["dialect"].asString() == "unknown",
                  "factory envelope: gen, nine label fields");
            check(v["cells"].size() == 3 && v["outcomes"].size() == 3 && v["outcomes"].asArray()[0]["state"].asString() == "delivered" &&
                      v["outcomes"].asArray()[0]["output_sha256"].size() == 1 && v["outcomes"].asArray()[1]["state"].asString() == "failed" &&
                      v["outcomes"].asArray()[1]["code"].asString() == "cli.malformed",
                  "one outcome per intended cell: delivered with its output hash, failed with its code");
            check(!v["study_eligible"].asBool() && !envelope::checkStudy(v).empty(), "a dev run is not a study");
        }
        Runner s;
        s.run = root / "study";
        RunOptions o;
        o.purpose = "study";
        auto refusedStudy = s.go(arm, pool(2), o);
        check(!refusedStudy.ok() && refusedStudy.error().code == "study.unpinned" && !fs::exists(s.run) && s.planted.sends == 0,
              "a study without protocol and pin-lock hashes is refused before anything is written or sent");
        o.purpose = "dev";
        o.protocolSha256 = std::string(64, 'a');
        auto stray = s.go(arm, pool(2), o);
        check(!stray.ok() && stray.error().code == "study.purpose", "study hashes on a dev run are refused");
        o.purpose = "study";
        o.pinLockSha256 = std::string(64, 'b');
        o.dialect = "funk";
        s.planted.answer = [](int) { return ok("SONG \"x\"\n"); };
        auto pinned = s.go(arm, pool(2), o);
        auto se = envelope::readEnvelope(s.run / "envelope.json");
        check(pinned.ok() && se.ok() && se.value()["study"]["pin_lock_sha256"].asString() == o.pinLockSha256 &&
                  se.value()["study_eligible"].asBool() && envelope::checkStudy(se.value()).empty(),
              "a pinned study with a known dialect is study eligible");
        auto pin = Json::parse(readFile(s.run / "run.json"));
        check(pin.ok() && pin.value()["study"]["protocol_sha256"].asString() == o.protocolSha256, "the study hashes are pinned in run.json");
        RunOptions other = o;
        other.protocolSha256 = std::string(64, 'c');
        auto mixed = s.go(arm, pool(2), other);
        check(!mixed.ok() && mixed.error().code == "factory.mixed", "other study hashes on the same folder are refused");
    }

    // --- four cells, jobs 2: bound, records before display, done
    {
        Runner r;
        r.run = root / "jobs";
        r.planted.answer = [](int) { return ok("SONG \"x\"\n"); };
        RunOptions o;
        o.jobs = 2;
        auto res = r.go(arm, pool(4), o);
        check(res.ok() && res.value().state == "done" && res.value().exitCode == 0, "four-cell run done");
        check(r.planted.peak <= 2 && r.planted.sends == 4, "at most 2 sends in flight, 4 sends");
        check(r.lines.size() == 4, "one line per attempt");
        const Json rec = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "replied" && rec["reply_sha256"].asString() == sha256Hex("SONG \"x\"\n"), "record holds the reply hash");
        // resume: nothing left, nothing sent
        r.planted.sends = 0;
        auto again = r.go(arm, pool(4), o);
        check(again.ok() && again.value().state == "done" && r.planted.sends == 0, "a finished run sends nothing again");
        // mixed: another arm on the same folder
        auto mixed = r.go(mockArm(root, "other"), pool(4), o);
        check(!mixed.ok() && mixed.error().code == "factory.mixed", "another factory arm label is refused (arms never pool)");
        check(!r.go(arm, pool(5), o).ok(), "another pool is refused");
        RunOptions bad;
        bad.jobs = 17;
        check(!r.go(arm, pool(4), bad).ok(), "jobs 17 refused");
    }

    // --- PAUSE and STOP files
    {
        Runner r;
        r.run = root / "flags";
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        (void)r.go(arm, pool(2), plan);
        check(setFlag(r.run, "PAUSE", true).ok(), "pause set");
        auto p = r.go(arm, pool(2));
        check(p.ok() && p.value().code == "factory.pause_file" && p.value().exitCode == 4 && r.planted.sends == 0, "PAUSE pauses before any send");
        (void)setFlag(r.run, "PAUSE", false);
        (void)setFlag(r.run, "STOP", true);
        auto s = r.go(arm, pool(2));
        check(s.ok() && s.value().code == "factory.stop_file" && s.value().exitCode == 5 && r.planted.sends == 0, "STOP stops before any send");
    }

    // --- subscription route: consent, usage reading unknown / stale / five-hour / weekly, fresh per send
    {
        Runner r;
        r.run = root / "usage";
        r.planted.subscription = true;
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(3), plan);
        auto noConsent = r.go(arm, pool(3));
        check(!noConsent.ok() && noConsent.error().code == "consent.required" && r.planted.sends == 0, "no consent: nothing sent");
        check(!writeConsent(r.run, "0000", r.clock, kTestProgramSha256).ok(), "consent with the wrong hash refused");
        check(writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "consent recorded for the plan");
        auto unknown = r.go(arm, pool(3));
        check(unknown.ok() && unknown.value().code == "factory.usage_unknown" && r.planted.sends == 0, "no reading: paused, nothing sent");
        check(writeUsage(r.run, 10, 20, r.clock - 700).ok(), "old reading written");
        auto stale = r.go(arm, pool(3));
        check(stale.ok() && stale.value().code == "factory.usage_stale" && r.planted.sends == 0, "reading older than 10 minutes: paused, nothing sent");
        // a fresh reading allows exactly one send: the next send needs a reading after that send's start
        (void)writeUsage(r.run, 10, 20, r.clock);
        r.clock += 1;
        auto one = r.go(arm, pool(3));
        check(one.ok() && (one.value().code == "factory.usage_stale" || one.value().code == "factory.usage_unsettled") &&
                  r.planted.sends == 1,
              "one fresh reading allows one send; then a named refusal (a parallel start stale by send count, or the unsettled pause)");
        check(!readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["budget"]["settled"].asBool(true),
              "a typed-in reading never settles the receipt");
        r.clock += 5;
        (void)writeUsage(r.run, 96, 20, r.clock);
        r.clock += 1;
        auto five = r.go(arm, pool(3));
        check(five.ok() && five.value().code == "cli.usage.five_hour_pause" && r.planted.sends == 1, "five-hour at 96%: paused");
        (void)writeUsage(r.run, 10, 100, r.clock);
        auto week = r.go(arm, pool(3));
        check(week.ok() && week.value().code == "cli.usage.weekly_stop" && week.value().exitCode == 5 && r.planted.sends == 1 &&
                  week.value().message.find("100% stop") != std::string::npos,
              "MG-3907: weekly 100%: stopped (exit 5), naming the 100% stop");
        check(!readJson(r.run / "usage.json").contains("five_hour_reported"), "MG-3770: a reading with a five-hour figure is written as before");
    }

    // --- MG-3907 (owner amendment 2026-12-22): weekly 79% and 99% send, one cell per fresh reading; 100% stops.
    {
        Runner r;
        r.run = root / "weekly_to_100";
        r.planted.subscription = true;
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(3), plan);
        check(writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-3907: consent");
        int want = 0;
        for (const double w : {79.0, 99.0}) {
            r.clock += 5;
            (void)writeUsage(r.run, 10, w, r.clock);
            r.clock += 1;
            auto sent = r.go(arm, pool(3));
            ++want;
            check(sent.ok() && sent.value().code != "cli.usage.weekly_stop" && r.planted.sends == want,
                  "MG-3907: weekly " + std::to_string(static_cast<int>(w)) + "%: one more cell sent");
        }
        r.clock += 5;
        (void)writeUsage(r.run, 10, 100, r.clock);
        r.clock += 1;
        auto stop = r.go(arm, pool(3));
        check(stop.ok() && stop.value().code == "cli.usage.weekly_stop" && stop.value().exitCode == 5 && r.planted.sends == 2,
              "MG-3907: weekly 100%: stopped before the third cell");
    }

    // --- MG-3770: a weekly-only usage.json (five_hour_percent null, five_hour_reported false)
    {
        Runner r;
        r.run = root / "weekly_only";
        r.planted.subscription = true;
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(3), plan);
        check(writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "weekly-only: consent");
        check(writeUsage(r.run, 0, 20, r.clock, false).ok(), "weekly-only reading written");
        const Json u = readJson(r.run / "usage.json");
        check(u["five_hour_percent"].isNull() && u["five_hour_reported"].isBool() && !u["five_hour_reported"].asBool(true) &&
                  u["weekly_percent"].asDouble() == 20.0,
              "usage.json: five_hour_percent null, five_hour_reported false");
        r.clock += 1;
        auto one = r.go(arm, pool(3));
        check(one.ok() && r.planted.sends == 1, "a weekly-only typed reading allows a send");
        const Json b = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["budget"]["usage_before"];
        check(b["five_hour_percent"].isNull() && !b["five_hour_reported"].asBool(true) && b["weekly_percent"].asDouble() == 20.0,
              "the attempt records the five-hour figure as not reported");
        r.clock += 5;
        (void)writeUsage(r.run, 0, 100, r.clock, false);
        r.clock += 1;
        auto week = r.go(arm, pool(3));
        check(week.ok() && week.value().code == "cli.usage.weekly_stop" && r.planted.sends == 1, "MG-3907: weekly-only at 100%: stopped");
        r.clock += 5;
        writeFile(r.run / "usage.json", "{\"five_hour_percent\":null,\"weekly_percent\":20,\"read_at\":" + std::to_string(r.clock) +
                                             ",\"source\":\"entered\",\"sends_seen\":1}");
        r.clock += 1;
        auto bad = r.go(arm, pool(3));
        check(bad.ok() && bad.value().code == "factory.usage_unknown" && r.planted.sends == 1,
              "a null five-hour figure without five_hour_reported false stays invalid");
    }

    // --- MG-3772: a cell a live runner is sending reads sending (live); a rerun on a live run is refused, nothing sent
    {
        Runner r;
        r.run = root / "live_send";
        r.planted.answer = [](int) { return ok("x"); };
        auto first = r.go(arm, pool(2));
        check(first.ok() && r.planted.sends == 2, "live: two mock cells sent");
        const fs::path recPath = r.run / "cells" / "001" / "attempt-1" / "record.json";
        Json rec = readJson(recPath);
        rec["state"] = Json("sending");  // planted: the record a runner writes before its send ends
        writeFile(recPath, rec.dump());
        writeFile(r.run / "runner.lock", Json(JsonObject{{"pid", Json(424242)}, {"start_time", Json("planted")}, {"host", Json("other-host")},
                                                         {"started_at", Json(r.clock)}, {"heartbeat_at", Json(r.clock)}, {"owner", Json("planted")},
                                                         {"epoch", Json(7)}}).dump());
        Liveness here;
        here.host = "this-host";  // the planted lock is on another host: live while its heartbeat is fresh
        auto st = runStatus(r.run, r.clock + 10, here);
        const Json c1 = st.value()["cells"].asArray().at(0);
        check(st.ok() && st.value()["runner_live"].asBool(false) && c1["state"].asString() == "sending" &&
                  c1["class"].asString() == "live" && c1["next_action"].asString().find("rerun --cell") == std::string::npos &&
                  c1["next_action"].asString().find("do not rerun") != std::string::npos,
              "AC-1: a live runner's sending cell reads sending (live) with no rerun advice");
        auto att = attention(r.run, r.clock + 10, kDefaultStallSeconds, here);
        bool listed = false;
        for (const auto& i : att.value()["items"].asArray())
            if (i["cell"].asInt() == 1) listed = true;
        check(att.ok() && !listed, "the needs-a-person list does not list a live send");
        check(runStatus(r.run, r.clock + 10 + kTakeoverSeconds + 1, here).value()["cells"].asArray().at(0)["state"].asString() == "uncertain",
              "an old heartbeat is not live: uncertain");
        {  // MG-4200: a running send that has written nothing; the clock is the test's
            Runner s;
            s.run = root / "silent";
            const fs::path file = s.run / "cells" / "001" / "attempt-1" / "record.json";
            const auto beat = [&](std::int64_t at) {  // the runner's heartbeat follows the test's clock
                if (!fs::exists(s.run / "runner.lock")) return;
                Json l = readJson(s.run / "runner.lock");
                l["heartbeat_at"] = Json(at);
                writeFile(s.run / "runner.lock", l.dump());
            };
            const auto cell = [&](std::int64_t at, const Liveness& who = {}) {
                beat(at);
                return runStatus(s.run, at, who).value()["cells"].asArray().at(0);
            };
            const auto says = [](const Json& c) { return c.contains("no_output_seconds") || c["note"].asString().find("no output") != std::string::npos; };
            s.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
            s.planted.during = [&](RouteSender& route) {
                const std::int64_t t0 = s.clock;
                const std::string record = readFile(file);
                check(!says(cell(t0 + 400)), "nothing is said for a route that has not called: it may not see its output");
                s.clock = t0 + 300;
                route.onNoOutput(false);
                const Json c = cell(t0 + 300);
                check(c["state"].asString() == "sending" && c["class"].asString() == "live" && c["no_output_seconds"].asInt() == 300 &&
                          c["note"].asString() == "no output for 5 min since the start; the request may have gone out; nothing is sent again by itself",
                      "factory status names a silent send after 5 minutes: " + c.dump());
                check(cell(t0 + 430)["no_output_seconds"].asInt() == 430 && cell(t0 + 430)["note"].asString().find("for 7 min") != std::string::npos,
                      "the status shows the time at every reading");
                check(!says(cell(t0 + 299)) && !says(cell(t0 - 50)), "no message when the clock was set back");
                Liveness dead;
                dead.alive = [](long long, const std::string&) { return false; };
                check(cell(t0 + 300, dead)["state"].asString() == "uncertain" && !says(cell(t0 + 300, dead)), "without a live runner nothing is said about output");
                fs::rename(s.run / "events.log", s.run / "events.away");
                check(!says(cell(t0 + 300)), "without the run's notes nothing is said");
                fs::rename(s.run / "events.away", s.run / "events.log");
                check(readFile(file) == record, "the attempt's record is unchanged");
                const auto seen = watchOnce(s.run, t0 + 310, kDefaultStallSeconds, 0);
                check(seen.ok() && seen.value().text.find("\tno_output\t1\t1\tsending\tfactory.no_output\n") != std::string::npos && !seen.value().ended &&
                          seen.value().exitCode == 0,
                      "factory watch shows the entry and goes on");
                // the state after a refused "first_output" entry: the last entry still says "no_output", but the stored answer has bytes
                writeFile(file.parent_path() / "stream.jsonl", "{}\n");
                check(!says(cell(t0 + 595)), "a song that is being written is never called silent, also when the entry about it is missing");
                writeFile(file.parent_path() / "stream.jsonl", "");
                check(says(cell(t0 + 595)), "an empty stored answer and the entry together give the message");
                s.clock = t0 + 590;
                route.onNoOutput(true);
                check(!says(cell(t0 + 595)), "after the first output the status says nothing any more");
                beat(t0 + 601);
                const auto stalled = watchOnce(s.run, t0 + 601, kDefaultStallSeconds, 0);
                check(stalled.ok() && stalled.value().stalled && stalled.value().text.find("\tfirst_output\t1\t1\tsending\t590\n") != std::string::npos,
                      "the new entries are no progress for the stall alarm");
            };
            RunOptions one;
            one.jobs = 1;
            const auto done = s.go(arm, pool(1), one);
            const auto printed = [&](const std::string& l) { return std::count(s.lines.begin(), s.lines.end(), l); };
            check(done.ok() && s.planted.sends == 1 && readJson(file)["state"].asString() == "replied" &&
                      printed("cell 1: Claude Code has written nothing for 5 min since its start. The request may have gone out; nothing is sent again by itself.") == 1 &&
                      printed("cell 1: output has come, 9 min after the start.") == 1,
                  "the run prints both lines once, sends nothing again and delivers the song");
            check(!says(cell(s.clock + 1000)), "an ended send is not named");

            Runner q;  // planted: the entry about the first output cannot be written; the runner writes it at a later heartbeat
            q.run = root / "silent-refused";
            q.planted.answer = s.planted.answer;
            q.planted.during = [&](RouteSender& route) {
                const fs::path log = q.run / "events.log", away = q.run / "events.away";
                route.onNoOutput(false);
                fs::rename(log, away);
                fs::create_directory(log);
                route.onNoOutput(true);
                fs::remove(log);
                fs::rename(away, log);
                check(readFile(log).find("\tno_output\t1\t1\t") != std::string::npos && readFile(log).find("first_output") == std::string::npos,
                      "the planted refusal of the entry worked");
                for (int i = 0; i < 100 && readFile(log).find("first_output") == std::string::npos; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
                check(readFile(log).find("\tfirst_output\t1\t1\tsending\t") != std::string::npos, "the missing entry is written at a heartbeat");
            };
            RunOptions soon;
            soon.jobs = 1;
            soon.heartbeatSeconds = 1;
            (void)q.go(arm, pool(1), soon);
            const std::string all = readFile(q.run / "events.log");
            check(all.find("first_output") == all.rfind("first_output"), "and only once");
        }
        const int before = r.planted.sends;
        RunOptions rerun;
        rerun.rerunCell = 1;
        rerun.liveness = here;
        r.clock += 10;
        auto busy = r.go(arm, pool(2), rerun);
        check(!busy.ok() && busy.error().code == "factory.runner_busy" && r.planted.sends == before,
              "AC-3: a rerun on a live run is refused and sends nothing");
        fs::remove(r.run / "runner.lock");
        auto gone = runStatus(r.run, r.clock, here);
        const Json g1 = gone.value()["cells"].asArray().at(0);
        check(gone.ok() && !gone.value()["runner_live"].asBool(true) && g1["state"].asString() == "uncertain" &&
                  g1["class"].asString() == "uncertain" && g1["next_action"].asString().find("factory rerun --cell 1") != std::string::npos,
              "AC-2: with no runner the cell is uncertain with the rerun advice, as before");
        check(cellStates(r.run, false).value()[0].state == "uncertain", "the default reading is unchanged");
    }

    // --- MG-3773: a reader failure's note (naming the kept report) is in the pause message; nothing is sent
    {
        Runner r;
        r.run = root / "reader_note";
        r.planted.subscription = true;
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(1), plan);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "reader note: consent");
        RunOptions o;
        o.usage = [] {
            UsageReading failed;
            failed.failureNote = "the usage report could not be read (cli.usage.reader_failed: x); its text is kept in usage-raw-20261220T030000Z.txt";
            return std::optional<UsageReading>(failed);
        };
        auto res = r.go(arm, pool(1), o);
        check(res.ok() && res.value().code == "factory.usage_unknown" && res.value().message.find("usage-raw-20261220T030000Z.txt") != std::string::npos &&
                  r.planted.sends == 0,
              "MG-3773: the pause names the kept report; nothing sent");
        check(readFile(r.run / "status.json").find("usage-raw-20261220T030000Z.txt") != std::string::npos, "the pause record names it");
    }

    // --- spend refusal stops, 429 pauses, a failure is never resent
    {
        Runner r;
        r.run = root / "spend";
        r.planted.answer = [](int n) {
            return n == 2 ? failed(FailureKind::SpendLimit, "cli.usage_limit", "the subscription usage limit was reached") : ok("x");
        };
        RunOptions o;
        o.jobs = 1;
        auto res = r.go(arm, pool(5), o);
        check(res.ok() && res.value().code == "factory.spend_refusal" && res.value().exitCode == 5, "spend refusal stops the run");
        check(r.planted.sends == 2, "no send after the spend refusal");
        Runner q;
        q.run = root / "rate";
        q.planted.answer = [](int n) { return n == 1 ? failed(FailureKind::RateLimited, "http.429", "rate limited") : ok("x"); };
        auto rate = q.go(arm, pool(3), o);
        check(rate.ok() && rate.value().code == "factory.rate_limited" && rate.value().exitCode == 4 && q.planted.sends == 1, "429 pauses");
        Runner busy;
        busy.run = root / "throttle";
        busy.planted.answer = [](int) { return failed(FailureKind::RateLimited, "cli.rate_limited", "the login's own limit was not reached"); };
        const auto throttled = busy.go(arm, pool(3), o);
        check(throttled.ok() && throttled.value().code == "factory.rate_limited" && busy.planted.sends == 1 &&
                  throttled.value().message.find("own limit was not reached") != std::string::npos,
              "a throttle pauses; the run says that the login's own limit was not reached");
        // MG-4047 FR-017: kind and code decide. A temporary server limit pauses, also when its words name a limit of the account;
        // the words count only for another provider's invalid request or server error, never for our own codes, and "login" never.
        struct Wording { const char* folder; FailureKind kind; const char* code; const char* words; const char* outcome; };
        for (const Wording& w : {Wording{"words-rate", FailureKind::RateLimited, "cli.rate_limited", "too many requests; your usage limit and login are fine", "factory.rate_limited"},
                                 Wording{"words-429", FailureKind::RateLimited, "http.429", "slow down; this is not the spend limit of your credit balance", "factory.rate_limited"},
                                 Wording{"words-busy", FailureKind::Overloaded, "http.529", "overloaded; no usage_limit or spending limit was reached", "factory.rate_limited"},
                                 Wording{"words-credit", FailureKind::InvalidRequest, "http.400", "Your credit balance is too low", "factory.spend_refusal"},
                                 Wording{"words-own", FailureKind::InvalidRequest, "cli.exit_1", "the usage limit was not read", ""},
                                 Wording{"words-login", FailureKind::InvalidRequest, "http.400", "the login page was returned", ""}}) {
            Runner said;
            said.run = root / w.folder;
            said.planted.answer = [&w](int) { return failed(w.kind, w.code, w.words); };
            const auto end = said.go(arm, pool(3), o);
            const std::string got = end.ok() ? end.value().code : end.error().code, wanted = w.outcome;
            check(wanted.empty() ? got != "factory.spend_refusal" && got != "factory.rate_limited"
                                 : got == wanted && said.planted.sends == 1 && end.value().exitCode == (wanted == "factory.rate_limited" ? 4 : 5),
                  std::string("the kind and code of a refusal decide, not its words, ") + w.folder + ": " + got);
        }
        q.planted.sends = 0;
        auto resume = q.go(arm, pool(3), o);
        check(resume.ok() && q.planted.sends == 2, "resume sends only the cells without an attempt (cell 1 not resent)");
    }

    // --- MG-4047: a usage limit ends the run at that cell; the next cell never starts; the cell stays open
    {
        auto limited = [](const std::string& kind, std::int64_t resetsAt) {
            SendOutcome o = failed(FailureKind::SpendLimit, "cli." + kind + "_limit", "planted " + kind + " limit; Claude Code wrote: resets 3:45pm");
            CliLimit l;
            l.kind = kind;
            l.source = "text";
            l.resetText = "3:45pm";
            l.resetsAt = resetsAt;
            if (kind == "model") l.model = "opus";
            o.limit = cliLimitJson(l);
            return o;
        };
        struct Case {
            const char* kind;
            const char* code;
            int exitCode;
        };
        RunOptions o;
        o.jobs = 1;
        for (const Case& c : {Case{"session", "factory.session_limit", 4}, Case{"weekly", "factory.weekly_limit", 5},
                              Case{"credit", "factory.credit_limit", 5}, Case{"model", "factory.model_limit", 5}}) {
            const std::string kind = c.kind;
            Runner r;
            r.run = root / ("limit-" + kind);
            r.planted.answer = [&](int n) { return n == 2 ? limited(kind, 0) : ok("x"); };
            auto res = r.go(arm, pool(4), o);
            check(res.ok() && res.value().code == c.code && res.value().exitCode == c.exitCode && r.planted.sends == 2,
                  kind + " limit: the run ends at cell 2, cell 3 never starts");
            const Json rec = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
            check(rec["state"].asString() == "refused" && rec["code"].asString() == "cli." + kind + "_limit" && rec["limit"]["kind"].asString() == kind &&
                      rec["limit"]["reset_text"].asString() == "3:45pm" && rec["limit"]["resets_at"].isNull() &&
                      rec["limit_answers"].isInt() && rec["limit_answers"].asInt() == 0,
                  kind + " limit: the record names the limit");
            const std::string next = rec["next_action"].asString();  // MG-4745: wait, or add credit; never a rerun
            check(next.find("rerun") == std::string::npos && res.value().message.find("rerun") == std::string::npos &&
                      next.find("Songs that were not sent yet go on with factory run after that.") != std::string::npos &&
                      next.find("Claude refused the request before it answered.") != std::string::npos &&
                      (kind == "credit" ? next.rfind("A spend or credit limit was reached. Add credit", 0) == 0 && next.find("Wait until") == std::string::npos
                                        : next.rfind("Wait until the ", 0) == 0 && next.find("usage limit") != std::string::npos) &&
                      (next.find("Runs of other models can go on.") != std::string::npos) == (kind == "model"),
                  kind + " limit: the advice is to wait or add credit: " + next);
            check(res.value().message.find(kind + " limit") != std::string::npos && res.value().message.find("stays open") != std::string::npos,
                  kind + " limit: the run says which");
            check(!readJson(r.run / "cells" / "001" / "attempt-1" / "record.json").contains("limit"), "a normal cell has no limit block");
            r.planted.sends = 0;
            r.planted.answer = [](int) { return ok("x"); };
            auto more = r.go(arm, pool(4), o);
            check(more.ok() && r.planted.sends == 2 && more.value().state == "incomplete" && more.value().exitCode == 3 &&
                      !fs::exists(r.run / "cells" / "002" / "attempt-2"),
                  kind + " limit: a later run sends cells 3 and 4 only and does not end as done");
            check(more.ok() && more.value().message == "1 cell was stopped by a usage limit and stays open; `factory status` shows what to do",
                  kind + " limit: the closing message names no rerun for it: " + (more.ok() ? more.value().message : std::string()));
            RunOptions again = o;
            again.rerunCell = 2;
            r.planted.sends = 0;
            check(r.go(arm, pool(4), again).ok() && r.planted.sends == 1 && r.go(arm, pool(4), o).value().state == "done",
                  kind + " limit: factory rerun sends the same cell; then the run is done");
        }
        // MG-4745: the words of the advice: reset known, not known and past; answers 0, 1, 2 and not known; the files; the other songs
        {
            UsageLimit u;
            u.limit.kind = "weekly";
            u.limit.resetsAt = 1798146000;
            const std::string open = "Wait until 2026-12-24 16:00 EST. The weekly usage limit resets then.";
            check(limitAdvice(u, false, 1798145999) == open, "reset known, answers not known: nothing is said about them");
            check(limitAdvice(u, true, 1798146000) == "The weekly usage limit was due to reset on 2026-12-24 16:00 EST. Songs that were not sent yet go on with factory run after that.",
                  "reset in the past: " + limitAdvice(u, true, 1798146000));
            u.answers = 0;
            check(limitAdvice(u, false, 1) == open + " Claude refused the request before it answered.", "no answer came");
            u.answers = 1;
            check(limitAdvice(u, false, 1) == open + " One answer came before the limit, without song text. It used allowance. Sending this song again uses allowance again.", "one answer without text");
            u.answers = 2;
            check(limitAdvice(u, false, 1) == open + " 2 answers came before the limit, without song text. They used allowance. Sending this song again uses allowance again.", "two answers without text");
            u.files = {"reply-1.txt", "reply-2.txt"};
            check(limitAdvice(u, false, 1) == open + " Text came before the limit: reply-1.txt, reply-2.txt. It is incomplete. Sending this song again is a new request and uses allowance again.", "every file is named");
            UsageLimit c;
            c.limit.kind = "credit";
            check(limitAdvice(c, false, 1) == "A spend or credit limit was reached. Add credit or change the limit in your account; waiting alone may not help.", "credit: waiting alone may not help");
            UsageLimit s;
            s.limit.kind = "session";
            s.limit.resetText = "3:45pm";
            check(limitAdvice(s, false, 1) == "Wait until the session usage limit resets (Claude Code wrote: resets 3:45pm). Your account page shows when.", "reset not known");
            s.limit = limitOfCode("cli.model_limit");
            s.limit.model = "opus";
            check(limitAdvice(s, false, 1) == "Wait until the usage limit of the model family opus resets. Your account page shows when. Runs of other models can go on.", "a model limit");
            check(limitOfCode("cli.usage_limit").kind == "unknown" && limitOfCode("cli.weekly_limit").kind == "weekly" && limitOfCode("cli.max_turns").kind.empty() &&
                      limitOpenCells(2) == "2 cells were stopped by a usage limit and stay open; `factory status` shows what to do", "the codes and the closing words");
        }
        // MG-4745: a mixed end counts both groups; a limit in the cell's record replaces an ended continuation; another ending keeps its name
        {
            Runner mix;
            mix.run = root / "limit-mixed";
            mix.planted.answer = [&](int n) { return n == 1 ? failed(FailureKind::Timeout, "cli.timeout", "planted") : n == 2 ? limited("weekly", 0) : ok("x"); };
            (void)mix.go(arm, pool(3), o);
            const auto end = mix.go(arm, pool(3), o);
            check(end.ok() && end.value().message == "1 cells are pending, uncertain, refused, failed or incomplete; rerun them only with `factory rerun`; "
                                                     "1 cell was stopped by a usage limit and stays open; `factory status` shows what to do",
                  "the closing message counts both: " + (end.ok() ? end.value().message : std::string()));
            for (const char* code : {"cli.continued", "cli.timeout"}) {
                const bool ended = std::string(code) == "cli.continued";
                Runner c;
                c.run = root / ("limit-ended-" + std::string(ended ? "continued" : "timeout"));
                c.planted.answer = [&](int n) {
                    if (n > 1) return ok("x");
                    SendOutcome x = limited("weekly", 0);
                    x.response.failure = makeFailure(ended ? FailureKind::LimitExceeded : FailureKind::Timeout, code, "planted");
                    StreamFacts f;
                    f.synthetic = true;
                    f.replies = {StreamReply{"a", "SONG 1\n", "", {}, true}, StreamReply{"b", "", "", {}, true}, StreamReply{"c", "SONG 3\n", "", {}, true}};
                    x.facts = f;
                    return x;
                };
                const auto res = c.go(arm, pool(3), o);
                const Json rec = readJson(c.run / "cells" / "001" / "attempt-1" / "record.json");
                if (!ended) {
                    check(rec["code"].asString() == "cli.timeout" && !rec.contains("limit") && !rec.contains("limit_answers"), "a time limit stays what it is, without a limit in the record");
                    const fs::path at = c.run / "cells" / "001" / "attempt-1";
                    check(readFile(at / "reply-1.txt") == "SONG 1\n" && readFile(at / "reply-3.txt") == "SONG 3\n" && !fs::exists(at / "reply-2.txt"), "a time limit keeps the texts that came");
                    check(rec["kept_files"].size() == 2 && !rec.contains("limit_text") &&
                              rec["next_action"].asString().find("Kept: reply-1.txt, reply-3.txt. This answer may be incomplete.") != std::string::npos,
                          "the texts before a time limit are named, and no usage limit is: " + rec["next_action"].asString());
                    continue;
                }
                check(res.ok() && res.value().code == "factory.weekly_limit" && c.planted.sends == 1 && rec["code"].asString() == "cli.weekly_limit" &&
                          rec["state"].asString() == "refused" && rec["class"].asString() == "spend" && rec["limit_answers"].asInt() == 3,
                      "an ended continuation with a limit is that limit, and the run stops: " + rec["code"].asString());
                const JsonArray files = rec["limit_text"]["files"].isArray() ? rec["limit_text"]["files"].asArray() : JsonArray{};
                check(files.size() == 2 && files[0].asString() == "reply-1.txt" && files[1].asString() == "reply-3.txt" &&
                          rec["next_action"].asString().find("reply-1.txt, reply-3.txt") != std::string::npos,
                      "every text is listed once and named: " + rec["next_action"].asString());
            }
        }
        // a reset time in seconds holds the run until then, also a rerun; a time that cannot be a session's end is ignored
        Runner h;
        h.run = root / "limit-hold";
        h.planted.answer = [&](int n) { return n == 1 ? limited("session", 1800003600) : ok("x"); };
        check(h.go(arm, pool(3), o).ok() && h.planted.sends == 1 && sessionLimitUntil(h.run, h.clock) == 1800003600, "the reset time is kept");
        h.clock += 3599;
        auto early = h.go(arm, pool(3), o);
        RunOptions again = o;
        again.rerunCell = 1;
        auto earlyRerun = h.go(arm, pool(3), again);
        check(early.ok() && early.value().code == "factory.session_limit" && early.value().exitCode == 4 && earlyRerun.ok() &&
                  earlyRerun.value().code == "factory.session_limit" && h.planted.sends == 1,
              "before the reset nothing is sent");
        h.clock += 1;
        check(h.go(arm, pool(3), o).ok() && h.planted.sends == 3, "after the reset the cells that were not sent go on");
        for (const std::int64_t after : {std::int64_t{6 * 3600 - 1}, std::int64_t{6 * 3600 + 1}}) {  // MG-4047 T009: at most six hours after the attempt
            const bool holds = after < 6 * 3600;
            Runner odd;
            odd.run = root / ("limit-odd-" + std::to_string(after));
            odd.planted.answer = [&](int n) { return n == 1 ? limited("session", 1800000000 + after) : ok("x"); };
            const auto first = odd.go(arm, pool(2), o);
            check(first.ok() && sessionLimitUntil(odd.run, odd.clock) == (holds ? 1800000000 + after : 0),
                  std::to_string(after) + " s after the attempt: " + (holds ? "the reset time holds" : "no session ends so late, nothing holds"));
            const auto next = odd.go(arm, pool(2), o);
            check(next.ok() && odd.planted.sends == (holds ? 1 : 2) && (next.value().code == "factory.session_limit") == holds,
                  std::to_string(after) + " s after the attempt: " + (holds ? "the next start sends nothing" : "the next start sends the open song"));
        }
    }

    // --- MG-4047: an ended login stops, an overload pauses; the same unknown error twice in a row stops, another one does not
    {
        RunOptions o;
        o.jobs = 1;
        struct Case {
            const char* name;
            FailureKind kind;
            const char* code;
            int exitCode;
        };
        for (const Case& c : {Case{"login", FailureKind::Authentication, "factory.login", 5}, Case{"overload", FailureKind::Overloaded, "factory.overload", 4}}) {
            Runner r;
            r.run = root / ("end-" + std::string(c.name));
            r.planted.answer = [&](int n) { return n == 1 ? failed(c.kind, "cli." + std::string(c.name), "planted") : ok("x"); };
            auto res = r.go(arm, pool(3), o);
            const Json rec = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
            check(res.ok() && res.value().code == c.code && res.value().exitCode == c.exitCode && r.planted.sends == 1 && rec["state"].asString() == "refused" &&
                      rec["next_action"].asString().find("factory rerun --cell 1") != std::string::npos,
                  std::string(c.name) + ": the run ends at cell 1 and the cell stays open");
        }
        auto unknown = [](const std::string& key) {
            SendOutcome x = failed(FailureKind::ServerError, "cli.error_result", "the CLI reported an error result");
            x.errorKey = key;
            return x;
        };
        Runner same;
        same.run = root / "error-same";
        same.planted.answer = [&](int n) { return n == 1 ? ok("x") : unknown("k"); };
        auto stopped = same.go(arm, pool(6), o);
        check(stopped.ok() && stopped.value().code == "factory.repeated_error" && stopped.value().exitCode == 5 && same.planted.sends == 3,
              "the same unknown error twice in a row stops the run");
        Runner mixed;
        mixed.run = root / "error-mixed";
        mixed.planted.answer = [&](int n) { return n == 1 || n == 3 ? unknown("k") : n == 4 ? unknown("other") : ok("x"); };
        auto went = mixed.go(arm, pool(5), o);
        check(went.ok() && went.value().state == "incomplete" && mixed.planted.sends == 5, "an unknown error that does not repeat keeps today's behaviour");
    }

    // --- MG-5006 (ruling 360): a wrong login or session, another model or an unknown failure stops the batch; the answer is kept
    {
        const std::string init = R"({"type":"system","subtype":"init","session_id":"s","model":"m","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none"})" "\n";
        const std::string said = R"({"type":"assistant","message":{"id":"a","model":"m","content":[{"type":"text","text":"SONG \"kept\""}],"stop_reason":"end_turn"}})" "\n";
        RunOptions o;
        o.jobs = 1;
        struct Case {
            const char* name;
            FailureKind kind;
            const char* code;
            const char* runCode;
            const char* words;
        };
        for (const Case& c : {Case{"key", FailureKind::PolicyRefused, "cli.api_key_source", "factory.api_key_source", "may have been charged to the account of the API key"},
                              Case{"open", FailureKind::PolicyRefused, "cli.isolation_void", "factory.isolation_void", "Switch off in Claude Code"},
                              Case{"model", FailureKind::PolicyRefused, "cli.model_swap", "factory.model_swap", "For another model, make a new plan"},
                              Case{"new", FailureKind::Unsupported, "cli.not_known_here", "factory.unknown_failure", "No rule knows this failure (cli.not_known_here)"}}) {
            Runner r;
            r.run = root / ("stops-" + std::string(c.name));
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(c.kind, c.code, "planted reason");
                x.rawStream = init + said;
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            const std::string tag = std::string("MG-5006 (") + c.name + "): ";
            check(res.ok() && res.value().code == c.runCode && res.value().exitCode == 5 && r.planted.sends == 1, tag + "one send, exit 5: " + (res.ok() ? res.value().code : res.error().code));
            const fs::path attempt = r.run / "cells" / "001" / "attempt-1";
            const Json rec = readJson(attempt / "record.json");
            check(rec["state"].asString() == "failed" && rec["code"].asString() == c.code && rec["reply_sha256"].asString().empty(), tag + "failed under its own code, no song");
            check(rec["stopped_text"]["files"].asArray().size() == 1 && readFile(attempt / "reply-1.txt") == "SONG \"kept\"", tag + "the text is kept and named");
            const std::string m = res.ok() ? res.value().message : std::string();
            for (const std::string& w : {std::string("Song 1: planted reason."), std::string(c.words), std::string("cells/001/attempt-1 (reply-1.txt)"),
                                         std::string("start the run again"), std::string("factory rerun --cell 1")})
                check(m.find(w) != std::string::npos, tag + "the message says \"" + w + "\": " + m);
            const auto again = r.go(arm, pool(2), o);
            check(again.ok() && r.planted.sends == 2 && readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied",
                  tag + "started again, only song 2 is sent");
        }
        // ruling 524: a server fault of the API says nothing about the login: that song fails, the batch goes on. The HTTP status decides:
        // Claude's own error body gives claude.api_error, other providers give openai.TYPE, and only a body without a type gives http.NNN.
        for (const auto& [code, status] : std::vector<std::pair<std::string, int>>{{"http.500", 500}, {"claude.api_error", 500}, {"openai.server_error", 503}}) {
            Runner r;
            r.run = root / ("server-" + code);
            r.planted.answer = [&, c = code, s = status](int n) {
                SendOutcome x = ok("x");
                if (n <= 2) {
                    x = failed(FailureKind::ServerError, c, "planted server error");
                    x.response.failure.httpStatus = s;
                }
                return x;
            };
            const auto res = r.go(arm, pool(3), o);
            check(res.ok() && r.planted.sends == 3 && res.value().state != "stopped" && res.value().state != "paused" &&
                      readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["state"].asString() == "failed" && !fs::exists(r.run / "cells" / "001" / "attempt-2") &&
                      readJson(r.run / "cells" / "003" / "attempt-1" / "record.json")["state"].asString() == "replied",
                  "ruling 524: " + code + " fails its song alone, every song is sent once: " + (res.ok() ? res.value().code + " " + res.value().message : res.error().code));
            std::istringstream lines(readFile(r.run / "events.log"));  // as if the program had ended before the end of the run was written
            std::string kept;
            for (std::string line; std::getline(lines, line);)
                if (line.find("\trunner_end\t") == std::string::npos) kept += line + "\n";
            writeFile(r.run / "events.log", kept);
            const auto next = r.go(arm, pool(3), o);
            check(next.ok() && next.value().state != "stopped" && r.planted.sends == 3,
                  "ruling 524: " + code + " in a record does not stop the next start: " + (next.ok() ? next.value().code + " " + next.value().message : next.error().code));
        }
        {  // nothing came: the message says so
            Runner r;
            r.run = root / "stops-empty";
            r.planted.answer = [](int) { return failed(FailureKind::Unsupported, "cli.start_failed", "the CLI program could not be started"); };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && r.planted.sends == 1 && res.value().message.find("No text came") != std::string::npos && res.value().message.find("The text that came") == std::string::npos,
                  "MG-5006: a failure without an answer claims none");
        }
        // a call that ended early, or that the model's safety check stopped, still shows which login it had
        const std::string stop = R"({"type":"result","subtype":"success","is_error":true,"stop_reason":"refusal","terminal_reason":"api_error","session_id":"s"})" "\n";
        for (const bool late : {true, false}) {
            Runner r;
            r.run = root / (late ? "stops-late" : "stops-safety");
            r.planted.answer = [&](int) {
                SendOutcome x = late ? failed(FailureKind::Timeout, "cli.timeout", "the CLI run passed its wall-clock limit") : failed(FailureKind::PolicyRefused, "cli.api_key_source", "planted reason");
                x.rawStream = init + said + (late ? std::string() : stop);
                x.identity = Json(JsonObject{{"cell", Json(JsonObject{{"stream", Json(JsonObject{{"failure_code", Json("cli.api_key_source")}, {"void_rule", Json("")}})}})}});
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "factory.api_key_source" && r.planted.sends == 1 &&
                      (!late || res.value().message.find("the call also ended with cli.timeout") != std::string::npos),
                  std::string("MG-5006: the login decides after ") + (late ? "a time limit: " : "a safety stop: ") + (res.ok() ? res.value().code + " " + res.value().message : res.error().code));
        }
        {  // two at a time: the song that already runs ends and is recorded, no third one starts
            Runner r;
            r.run = root / "stops-two";
            r.planted.gather = 2;
            r.planted.answer = [](int n) { return n == 1 ? failed(FailureKind::PolicyRefused, "cli.isolation_void", "planted reason") : ok("x"); };
            RunOptions two;
            two.jobs = 2;
            const auto res = r.go(arm, pool(3), two);
            check(res.ok() && res.value().code == "factory.isolation_void" && readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied",
                  "MG-5006: a song that already ran is recorded, and the batch is stopped");
        }
        {  // FR-009: a record of an earlier version with the label "another model" stops no later start; it is not rewritten
            Runner r;
            r.run = root / "old-label";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(FailureKind::PolicyRefused, "cli.model_swap", "invented older reading");
                x.rawStream = init + said + R"({"type":"assistant","message":{"id":"b","model":"<synthetic>","content":[{"type":"text","text":"Planted trouble."}]}})" "\n";
                return x;
            };
            (void)r.go(arm, pool(3), o);
            const fs::path file = r.run / "cells" / "001" / "attempt-1" / "record.json";
            JsonObject old = readJson(file).asObject();  // as an earlier version wrote it
            old.erase("stopped_text");
            writeFile(file, Json(old).dump() + "\n");
            const std::string before = readFile(file);
            const auto res = r.go(arm, pool(3), o);
            check(res.ok() && r.planted.sends == 3 && res.value().state != "stopped" && res.value().state != "paused" && readFile(file) == before,
                  "MG-5006: an old label stops nothing: " + (res.ok() ? res.value().code : res.error().code));
            check(runStatus(r.run).ok(), "MG-5006: a run with an old label can be read");
            RunOptions again = o;
            again.rerunCell = 1;
            const auto rerun = r.go(arm, pool(3), again);
            check(rerun.ok() && r.planted.sends == 4, "MG-5006: a song with an old label can be sent again by the person: " + (rerun.ok() ? rerun.value().code : rerun.error().code));
        }
        // FR-003, FR-004: an error class that the reader does not know stops at once; the others at the second of the same kind
        {
            Runner r;
            r.run = root / "unknown-class";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(FailureKind::MalformedResponse, "cli.uncertain", "an error of a kind not known here ('planted_class')");
                x.identity = Json(JsonObject{{"cell", Json(JsonObject{{"stream", Json(JsonObject{{"failure_code", Json("cli.uncertain")}, {"unknown_error_class", Json("planted_class")}})}})}});
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "factory.unknown_failure" && res.value().exitCode == 5 && r.planted.sends == 1 && res.value().message.find("planted_class") != std::string::npos,
                  "MG-5006: an unknown error class stops the batch: " + (res.ok() ? res.value().message : res.error().code));
        }
        // each with the kind that Claude Code's reader gives it
        for (const auto& [kind, code] : std::vector<std::pair<FailureKind, const char*>>{{FailureKind::ServerError, "cli.execution_error"},
                 {FailureKind::MalformedResponse, "cli.uncertain"}, {FailureKind::MalformedResponse, "cli.malformed"}}) {
            Runner r;
            r.run = root / ("twice-" + std::string(code).substr(4));
            r.planted.answer = [&, k = kind, c = code](int n) {
                SendOutcome x = failed(k, c, "planted");
                x.errorKey = n == 1 ? "a" : "b";  // the first differs from the second: no brake yet
                return x;
            };
            const auto res = r.go(arm, pool(5), o);
            check(res.ok() && res.value().code == "factory.repeated_error" && res.value().exitCode == 5 && r.planted.sends == 3,
                  std::string("MG-5006: ") + code + " twice in a row stops the batch: " + (res.ok() ? res.value().code : res.error().code));
        }
        {  // a program that never started: the message claims no payment
            Runner r;
            r.run = root / "not-started";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(FailureKind::Unsupported, "cli.start_failed", "planted");
                x.reachedModel = false;
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && r.planted.sends == 1 && res.value().message.find("pay again") == std::string::npos &&
                      res.value().message.find("Nothing was sent for this song") != std::string::npos && res.value().message.find("(cli.start_failed)") != std::string::npos &&
                      readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["next_action"].asString().find("pay again") == std::string::npos,
                  "MG-5006: nothing was started, so nothing is said to be paid again: " + (res.ok() ? res.value().message : res.error().code));
        }
        // another model: also after a call that ended early, and after a safety stop whose messages all came from that model
        for (const char* ended : {"cli.timeout", "cli.output_too_large", "cli.continued", ""}) {
            const bool safety = !*ended;
            Runner r;
            r.run = root / ("model-late-" + std::string(safety ? "safety" : std::string(ended).substr(4)));
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(safety ? FailureKind::PolicyRefused : FailureKind::Timeout, safety ? "cli.model_swap" : ended, "planted ending");
                x.rawStream = init + said + (safety ? stop : std::string());
                x.identity = Json(JsonObject{{"cell", Json(JsonObject{{"stream", Json(JsonObject{{"failure_code", Json("cli.model_swap")}, {"void_rule", Json("")}})}})}});
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "factory.model_swap" && r.planted.sends == 1,
                  std::string("MG-5006: another model decides after ") + (safety ? "a safety stop: " : std::string(ended) + ": ") + (res.ok() ? res.value().code : res.error().code));
        }
        {  // three songs, two at a time, a slow after-send reading of song 1: the stop is there before it, so song 3 never starts
            Runner r;
            r.run = root / "stops-before-reading";
            r.planted.subscription = true;
            r.planted.gather = 2;
            std::atomic<int> reads{0};
            std::atomic<bool> reading{false}, askedAgain{false};
            std::atomic<std::int64_t> t{1800000000};
            const auto waitFor = [](const std::atomic<bool>& what, int seconds) {
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
                while (!what && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            };
            r.planted.answer = [&](int n) {
                if (n == 1) return failed(FailureKind::PolicyRefused, "cli.api_key_source", "planted reason");
                if (n == 2) waitFor(reading, 30);
                return ok("x");
            };
            RunOptions plan;
            plan.dryRun = true;
            const auto planned = r.go(sideBySide, pool(3), plan);
            (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
            RunOptions two;
            two.jobs = 2;
            two.clock = [&t] { return ++t; };
            two.usage = [&]() -> std::optional<UsageReading> {
                const int k = ++reads;  // 1, 2: before songs 1 and 2; 3: after song 1; 5: a job asks for song 3
                if (k == 3) {
                    reading = true;
                    waitFor(askedAgain, 5);
                }
                if (k >= 5) askedAgain = true;
                return UsageReading{10, 20, t.load(), "planted"};
            };
            const auto res = r.go(sideBySide, pool(3), two);
            check(res.ok() && res.value().code == "factory.api_key_source" && r.planted.sends == 2 && !fs::exists(r.run / "cells" / "003" / "attempt-1"),
                  "MG-5006: no third song starts while song 1 is still being recorded: sends " + std::to_string(r.planted.sends.load()) + " " + (res.ok() ? res.value().code : res.error().code));
        }
        {  // the run has already stopped for another reason: the API key of the other song is named too
            Runner r;
            r.run = root / "stops-both";
            r.planted.gather = 2;
            r.planted.answer = [](int n) {
                return n == 1 ? failed(FailureKind::PolicyRefused, "cli.isolation_void", "first planted reason") : failed(FailureKind::PolicyRefused, "cli.api_key_source", "second planted reason");
            };
            RunOptions two;
            two.jobs = 2;
            const auto res = r.go(arm, pool(3), two);
            const std::string said2 = res.ok() ? res.value().message : res.error().code;
            check(r.planted.sends == 2 && said2.find("first planted reason") != std::string::npos && said2.find("second planted reason") != std::string::npos && said2.find("also showed") != std::string::npos,
                  "MG-5006: both reasons are in the message: " + said2);
        }
        {  // the answer cannot be stored and shows an API key: the stop for the file keeps its code, the key is named
            Runner r;
            r.run = root / "stops-unsaved-key";
            r.planted.answer = [&](int) {
                SendOutcome x = failed(FailureKind::PolicyRefused, "cli.api_key_source", "planted reason");
                x.rawStream = init + said;
                x.streamUnsaved = true;
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "factory.reply_unsaved" && r.planted.sends == 1 && res.value().message.find("also showed: planted reason") != std::string::npos,
                  "MG-5006: an unsaved answer and an API key are both named: " + (res.ok() ? res.value().code + " " + res.value().message : res.error().code));
        }
        {  // an open session and an API key together: both are named
            Runner r;
            r.run = root / "open-and-key";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(FailureKind::PolicyRefused, "cli.isolation_void", "the session loaded a plugin");
                x.identity = Json(JsonObject{{"cell", Json(JsonObject{{"stream", Json(JsonObject{{"failure_code", Json("cli.isolation_void")}, {"auth_source", Json("PLANTED")}})}})}});
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "factory.isolation_void" && res.value().message.find("charged to the account of the API key") != std::string::npos,
                  "MG-5006: the API key is named beside the open session: " + (res.ok() ? res.value().message : res.error().code));
        }
        {  // the network was closed while the song ran, and it had used an API key: the pause names the key
            Runner r;
            r.run = root / "offline-and-key";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(FailureKind::PolicyRefused, "net.offline", "the network mode is Offline");
                x.reachedModel = true;
                x.identity = Json(JsonObject{{"cell", Json(JsonObject{{"stream", Json(JsonObject{{"failure_code", Json("net.offline")}, {"auth_source", Json("PLANTED")}})}})}});
                return x;
            };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && res.value().code == "net.offline" && r.planted.sends == 1 && res.value().message.find("charged to the account of the API key") != std::string::npos,
                  "MG-5006: a pause by Offline names the API key too: " + (res.ok() ? res.value().code + " " + res.value().message : res.error().code));
        }
        // a failure of one song only: the next song is sent, for every such code
        const std::vector<std::pair<FailureKind, const char*>> alone = {
            {FailureKind::Refusal, "cli.safety_stop"},          {FailureKind::MalformedResponse, "cli.malformed"},
            {FailureKind::MalformedResponse, "cli.empty_reply"}, {FailureKind::Timeout, "cli.timeout"},               {FailureKind::Timeout, "cli.idle_timeout"},
            {FailureKind::ServerError, "cli.error_result"},     {FailureKind::ServerError, "cli.execution_error"},   {FailureKind::LimitExceeded, "cli.max_turns"},
            {FailureKind::LimitExceeded, "cli.continued"},      {FailureKind::LimitExceeded, "cli.output_too_large"}, {FailureKind::InvalidRequest, "cli.prompt_too_long"}};
        for (const auto& [kind, code] : alone) {
            Runner r;
            r.run = root / ("goes-on-" + std::string(code).substr(4));
            const SendOutcome first = failed(kind, code, "planted");
            r.planted.answer = [&first](int n) { return n == 1 ? first : ok("x"); };
            const auto res = r.go(arm, pool(2), o);
            check(res.ok() && r.planted.sends == 2 && res.value().state != "stopped" && res.value().state != "paused" &&
                      readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied",
                  std::string("MG-5006: after ") + code + " the batch goes on with song 2: " + (res.ok() ? res.value().code : res.error().code));
        }
    }

    // --- MG-4369 T036 (SC-005): an old record without `repeats` reads as before (not measured, no note); one with it says so
    {
        Runner r;
        r.run = root / "old_records";
        r.planted.answer = [](int) { return ok("x"); };
        auto done = r.go(arm, pool(2));
        check(done.ok() && r.planted.sends == 2, "old records: two mock cells sent");
        const fs::path oldPath = r.run / "cells" / "001" / "attempt-1" / "record.json";
        const fs::path newPath = r.run / "cells" / "002" / "attempt-1" / "record.json";
        check(!readJson(oldPath).contains("repeats"), "a route with no stream writes no repeats (absent = not measured)");
        const auto before = runStatus(r.run, r.clock + 10);
        Json measured = readJson(newPath);
        CliRepeatLine a1, a2;
        a1.attempt = 1;
        a1.error = "unknown";
        a2.attempt = 2;
        a2.error = "rate_limit";
        a2.status = 429;
        measured["repeats"] = cliRepeatsJson({a1, a2}, {});
        writeFile(newPath, measured.dump());
        const auto after = runStatus(r.run, r.clock + 10);
        const Json o0 = before.value()["cells"].asArray().at(0), o1 = after.value()["cells"].asArray().at(0);
        check(before.ok() && after.ok() && o0.dump() == o1.dump() && !o1.contains("repeats") && !o1.contains("repeats_note"),
              "the old record reads exactly as before: no repeats, no note");
        const Json n1 = after.value()["cells"].asArray().at(1);
        check(n1["repeats"]["count"].asInt(-1) == 2 && n1["repeats_note"].asString().find("repeated the request 2 times") != std::string::npos,
              "a record with repeats shows the count and the plain words");
        check(cellStates(r.run).value()[0].repeats.isNull() && cellStates(r.run).value()[0].repeatsNote.empty(),
              "the old record's cell holds no repeats");
    }
    // --- MG-5006: the program ended between such an answer and the stop. The next start judges the stored output by the rules of the live
    // answer, keeps its text and stops before its first send; the start after that sends the songs that are left.
    {
        const auto initLine = [](const std::string& model, const std::string& key, const std::string& plugins = "") {
            return R"({"type":"system","subtype":"init","session_id":"s","model":")" + model + R"(","tools":[],"mcp_servers":[],"plugins":[)" + plugins + R"(],"apiKeySource":")" + key + "\"}\n";
        };
        const auto saidLine = [](const std::string& model) {
            return R"({"type":"assistant","message":{"id":"a","model":")" + model + R"(","content":[{"type":"text","text":"SONG \"kept\""}],"stop_reason":"end_turn"}})" "\n";
        };
        const std::string key = initLine("mock-model", "ANTHROPIC_API_KEY"), clean = initLine("mock-model", "none"), said = saidLine("mock-model");
        const auto unfinished = [](Runner& r, int cell, const std::string& stream) {  // as a program leaves it that ended before the outcome
            const fs::path attempt = r.run / "cells" / ("00" + std::to_string(cell)) / "attempt-1";
            writeFile(attempt / "record.json", Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("sending")}, {"started_at", Json(r.clock - 100)},
                                                               {"request_sha256", readJson(r.run / "run.json")["cells"].asArray()[static_cast<std::size_t>(cell - 1)]["request_sha256"]}}).dump());
            writeFile(attempt / "stream.jsonl", stream);
            const fs::path log = r.run / "events.log";  // the runner writes this line before each send (MG-4833)
            writeFile(log, (fs::exists(log) ? readFile(log) : std::string()) + "2027-01-15T08:00:00Z\tstart\t" + std::to_string(cell) + "\t1\tsending\t\n");
        };
        const auto planned = [&](Runner& r, const std::string& name, int songs) {
            r.run = root / name;
            r.planted.answer = [](int) { return ok("x"); };
            RunOptions plan;
            plan.dryRun = true;
            (void)r.go(arm, pool(songs), plan);
        };
        const auto shown = [](const Result<RunResult>& res) { return res.ok() ? res.value().code + " " + res.value().message : res.error().code + " " + res.error().message; };
        RunOptions one;
        one.jobs = 1;
        struct Kept {
            const char* name;
            std::string stream;
            const char* code;
            const char* words;
            bool text;
        };
        for (const Kept& k : {Kept{"key", key + said, "factory.api_key_source", "may have been charged", true},
                              Kept{"key-cut-line", key + R"({"type":"assistant","message":{"id":"a","mo)", "factory.api_key_source", "No text came", false},
                              Kept{"open", initLine("mock-model", "none", R"({"name":"p"})") + said, "factory.isolation_void", "plugin", true},
                              Kept{"open-and-key", initLine("mock-model", "ANTHROPIC_API_KEY", R"({"name":"p"})") + said, "factory.isolation_void", "also used an API key", true},
                              Kept{"model", initLine("other-model", "none") + saidLine("other-model"), "factory.model_swap", "which models your login can use", true},
                              Kept{"no-init", said, "factory.isolation_void", "nothing", true}}) {
            const std::string tag = std::string("MG-5006, ended before the stop (") + k.name + "): ";
            Runner r;
            planned(r, "stops-killed-" + std::string(k.name), 3);
            unfinished(r, 1, k.stream);
            const fs::path attempt = r.run / "cells" / "001" / "attempt-1";
            const std::string record = readFile(attempt / "record.json");
            const auto res = r.go(arm, pool(3), one);
            check(res.ok() && res.value().code == k.code && res.value().exitCode == 5 && r.planted.sends == 0, tag + "stopped before the first send: " + shown(res));
            const std::string m = res.ok() ? res.value().message : std::string();
            check(m.find(" This is from an earlier start, not from this one. The batch stops, so that you can check it first.") != std::string::npos,
                  tag + "the message says that the fault is not from this start: " + m);
            check(m.find("Song 1: ") == 0 && m.find(k.words) != std::string::npos && m.find(k.text ? "cells/001/attempt-1 (reply-1.txt)" : "cells/001/attempt-1") != std::string::npos,
                  tag + "the message names the song, the fault and the kept answer: " + m);
            check(!k.text || readFile(attempt / "reply-1.txt") == "SONG \"kept\"", tag + "the text of the answer is kept");
            const auto states = cellStates(r.run).value();
            check(states[0].state == "failed" && states[0].attempt == 1 && states[1].attempt == 0 && states[2].attempt == 0 && readFile(attempt / "record.json") == record,
                  tag + "song 1 failed, its record is as it was, and no other song was started");
            const auto again = r.go(arm, pool(3), one);
            check(again.ok() && r.planted.sends == 2 && again.value().state != "stopped" && !fs::exists(r.run / "cells" / "001" / "attempt-2"),
                  tag + "started again, the two other songs are sent and song 1 is not: " + shown(again));
        }
        {  // the stored output is there and can't be read: nobody knows whether text came
            Runner r;
            planned(r, "stops-killed-unreadable", 2);
            unfinished(r, 1, "");
            const fs::path stream = r.run / "cells" / "001" / "attempt-1" / "stream.jsonl";
            fs::remove(stream);
            writeFile(stream / "in-the-way", "x");
            const auto res = r.go(arm, pool(2), one);
            const std::string m = shown(res);
            check(res.ok() && res.value().code == "factory.isolation_void" && r.planted.sends == 0 && m.find("(stream.jsonl) can't be read") != std::string::npos &&
                      m.find("The output is in cells/001/attempt-1; whether text came is not known.") != std::string::npos && m.find("No text came") == std::string::npos,
                  "MG-5006, ended before the stop: an output that can't be read is said to be that: " + m);
            const auto again = r.go(arm, pool(2), one);
            check(again.ok() && r.planted.sends == 1 && again.value().state != "stopped", "MG-5006: and then song 2 is sent: " + shown(again));
        }
        {  // the stop can't be marked as told: it comes again and names the file
            const char* file = "cells/001/attempt-1/recovery.json";
            Runner r;
            planned(r, "stops-killed-again-recovery", 2);
            unfinished(r, 1, key + said);
            std::error_code none;
            fs::remove(r.run / file, none);
            writeFile(r.run / file / "in-the-way", "x");
            for (int k = 1; k <= 2; ++k) {
                const auto res = r.go(arm, pool(2), one);
                const std::string m = shown(res), again = std::string(" This stop comes again at every start until ") + file + " can be read and written.";
                check(res.ok() && res.value().code == "factory.api_key_source" && r.planted.sends == 0 && m.find(again) != std::string::npos && m.find(again) == m.rfind(again),
                      std::string("MG-5006: the file that brings the stop back is named, start ") + std::to_string(k) + ": " + m);
            }
            fs::remove_all(r.run / file);
            (void)r.go(arm, pool(2), one);
            const auto after = r.go(arm, pool(2), one);
            check(after.ok() && r.planted.sends == 1 && after.value().state != "stopped", std::string("MG-5006: once ") + file + " can be used, the song that is left is sent: " + shown(after));
        }
        {  // events.log can't be read: MG-4833 refuses every start and names it; with the file back, the stop is told and then the rest is sent
            Runner r;
            planned(r, "stops-killed-again-events", 2);
            unfinished(r, 1, key + said);
            const fs::path log = r.run / "events.log";
            const std::string kept = readFile(log);
            fs::remove(log);
            writeFile(log / "in-the-way", "x");
            for (int k = 1; k <= 2; ++k) {
                const auto res = r.go(arm, pool(2), one);
                check(!res.ok() && res.error().code == "factory.record_unreadable" && r.planted.sends == 0 && res.error().message.find("events.log") != std::string::npos,
                      "MG-5006 with MG-4833: a list of the started songs that can't be read is named, start " + std::to_string(k) + ": " + shown(res));
            }
            fs::remove_all(log);
            writeFile(log, kept);
            const auto told = r.go(arm, pool(2), one);
            check(told.ok() && told.value().code == "factory.api_key_source" && r.planted.sends == 0, "MG-5006: with events.log back, the stop is told first: " + shown(told));
            const auto after = r.go(arm, pool(2), one);
            check(after.ok() && r.planted.sends == 1 && after.value().state != "stopped", "MG-5006: and then the song that is left is sent: " + shown(after));
        }
        {  // events.log is gone and the person approves the plan again without it: the stop is told, and no song without a folder is sent
            Runner r;
            planned(r, "stops-killed-log-approved", 3);
            unfinished(r, 1, key + said);
            fs::remove(r.run / "events.log");
            const auto refused = r.go(arm, pool(3), one);
            check(!refused.ok() && refused.error().code == "factory.record_unreadable" && r.planted.sends == 0, "MG-5006 with MG-4833: without events.log the start is refused: " + shown(refused));
            const Status yes = writeConsent(r.run, planSha256(readJson(r.run / "run.json")), r.clock, kTestProgramSha256);
            check(yes.ok(), "MG-5006 with MG-4833: the plan is approved without the file" + (yes.ok() ? std::string() : ": " + yes.error().message));
            const auto told = r.go(arm, pool(3), one);
            check(told.ok() && told.value().code == "factory.api_key_source" && told.value().exitCode == 5 && r.planted.sends == 0 &&
                      told.value().message.find("Song 1: ") == 0 && told.value().message.find("may have been charged") != std::string::npos,
                  "MG-5006 with MG-4833: after that approval the stop is told before any send: " + shown(told));
            for (int k = 1; k <= 2; ++k) {
                const auto after = r.go(arm, pool(3), one);
                check(after.ok() && after.value().state != "stopped" && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "002" / "attempt-1") &&
                          !fs::exists(r.run / "cells" / "003" / "attempt-1") && !fs::exists(r.run / "cells" / "001" / "attempt-2"),
                      "MG-4833: a song without a folder may have been sent, so it is not sent again in this plan, start " + std::to_string(k) + ": " + shown(after));
            }
        }
        {  // events.log can't be written at a live stop: the person hears that the stop comes again
            Runner r;
            r.run = root / "stops-log-blocked";
            r.planted.answer = [&](int) {
                fs::remove(r.run / "events.log");
                writeFile(r.run / "events.log" / "in-the-way", "x");
                return failed(FailureKind::PolicyRefused, "cli.api_key_source", "planted reason");
            };
            const auto res = r.go(arm, pool(2), one);
            const std::string m = shown(res);
            check(res.ok() && r.planted.sends == 1 && m.find(" until events.log can be read and written.") != std::string::npos && m.find("earlier start") == std::string::npos &&
                      readJson(r.run / "status.json")["message"].asString() == res.value().message,
                  "MG-5006: a live stop that events.log can't take: " + m);
        }
        {  // the message is stored before events.log says that it was told
            Runner r;
            r.run = root / "stops-order";
            r.planted.answer = [](int) { return failed(FailureKind::PolicyRefused, "cli.api_key_source", "planted reason"); };
            std::string message, log;
            RunOptions seen = one;
            seen.onStep = [&](const char* step, int) {
                if (std::string(step) != "status") return;
                message = readJson(r.run / "status.json")["message"].asString();
                log = readFile(r.run / "events.log");
            };
            const auto res = r.go(arm, pool(2), seen);
            check(res.ok() && !message.empty() && message == res.value().message && !log.empty() && log.find("\trunner_end\t") == std::string::npos &&
                      log.find("\tstop\t0\t") == std::string::npos && readFile(r.run / "events.log").find("\trunner_end\t") != std::string::npos,
                  "MG-5006: status.json holds the message before events.log has the end: " + message + " | " + log);
        }
        {  // recovery.json says that a key was used with a label; a file with the word of an earlier version reads the same
            Runner r;
            planned(r, "stops-killed-key-word", 2);
            unfinished(r, 1, initLine("mock-model", "ANTHROPIC_API_KEY", R"({"name":"p"})") + said);
            (void)recoverSending(r.run, r.clock);
            const fs::path file = r.run / "cells" / "001" / "attempt-1" / "recovery.json";
            Json stored = readJson(file);
            check(stored["auth_source"].asString() == "api_key_source", "MG-5006: recovery.json says that an API key was used: " + stored.dump());
            std::error_code none;
            fs::remove(r.run / "events.log", none);  // so that no run has told the fault yet
            for (const auto& [word, used] : std::vector<std::pair<std::string, bool>>{{"api_key_source", true}, {"api_key", true}, {"none", false}, {"", false}}) {
                stored["auth_source"] = Json(word);
                writeFile(file, stored.dump());
                const auto faults = untoldFaults(r.run);
                check(faults.size() == 1 && faults[0].code == "cli.isolation_void" && faults[0].keyToo == used, "MG-5006: auth_source '" + word + "' in recovery.json");
            }
        }
        {  // two at a time: both answers are told at once, and nothing is sent
            Runner r;
            planned(r, "stops-killed-two", 4);
            unfinished(r, 1, key + said);
            unfinished(r, 2, initLine("mock-model", "none", R"({"name":"p"})") + said);
            RunOptions two;
            two.jobs = 2;
            const auto res = r.go(arm, pool(4), two);
            check(res.ok() && res.value().code == "factory.api_key_source" && r.planted.sends == 0 && res.value().message.find("Song 2 also showed: ") != std::string::npos,
                  "MG-5006, ended before the stop, two at a time: no send, both songs named: " + shown(res));
            const auto again = r.go(arm, pool(4), two);
            check(again.ok() && r.planted.sends == 2 && again.value().state != "stopped", "MG-5006: and then songs 3 and 4 are sent: " + shown(again));
        }
        {  // a rerun is a start too: first the stop, then the person's second yes
            Runner r;
            planned(r, "stops-killed-rerun", 2);
            unfinished(r, 1, key + said);
            RunOptions rerun = one;
            rerun.rerunCell = 1;
            rerun.acceptUncertain = true;  // MG-4409
            const auto res = r.go(arm, pool(2), rerun);
            check(res.ok() && res.value().code == "factory.api_key_source" && r.planted.sends == 0, "MG-5006, ended before the stop: a rerun stops first: " + shown(res));
            const auto again = r.go(arm, pool(2), rerun);
            check(again.ok() && r.planted.sends == 1 && fs::exists(r.run / "cells" / "001" / "attempt-2" / "record.json"), "MG-5006: and sends the song when it is asked again: " + shown(again));
        }
        for (const auto& [name, stream] : std::vector<std::pair<std::string, std::string>>{{"nothing", ""}, {"first-line-cut", key.substr(0, 40)}, {"clean", clean + said}}) {
            Runner r;  // no fault is seen: the song stays uncertain as before, and the next one is sent
            planned(r, "stops-killed-" + name, 2);
            unfinished(r, 1, stream);
            const auto res = r.go(arm, pool(2), one);
            const auto states = cellStates(r.run).value();
            check(res.ok() && r.planted.sends == 1 && states[0].state == "uncertain" && states[0].code == "factory.runner_gone",
                  "MG-5006, ended before the stop (" + name + "): uncertain, nothing is claimed: " + shown(res));
        }
        {  // the record was finished, and the program ended before the run could say why it stops: the same message, once
            Runner r;
            r.run = root / "stops-killed-late";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                CliExpectations e;
                e.model = "mock-model";
                SendOutcome x;
                x.response = parseCliStream(key + said, e, false).response;
                x.rawStream = key + said;
                return x;
            };
            const auto live = r.go(arm, pool(2), one);
            check(live.ok() && live.value().code == "factory.api_key_source" && r.planted.sends == 1, "MG-5006: the live stop: " + shown(live));
            std::istringstream lines(readFile(r.run / "events.log"));
            std::string kept;
            for (std::string line; std::getline(lines, line);)
                if (line.find("\tstop\t0\t") == std::string::npos && line.find("\trunner_end\t") == std::string::npos) kept += line + "\n";
            writeFile(r.run / "events.log", kept);
            const auto res = r.go(arm, pool(2), one);
            std::string later = live.ok() ? live.value().message : std::string();  // the live message, and that it is not from this start
            const std::string stops = " The batch stops, because the next song would go the same way.";
            if (const auto at = later.find(stops); at != std::string::npos)
                later.replace(at, stops.size(), " This is from an earlier start, not from this one. The batch stops, so that you can check it first.");
            check(res.ok() && live.ok() && res.value().code == live.value().code && res.value().message == later && later != live.value().message && r.planted.sends == 1,
                  "MG-5006: ended after the record and before the stop: the same message as from an earlier start, no send: " + shown(res));
            const auto again = r.go(arm, pool(2), one);
            check(again.ok() && r.planted.sends == 2 && again.value().state != "stopped", "MG-5006: and then the song that is left is sent: " + shown(again));
            Runner k;  // the same answer, judged from the stored output alone
            planned(k, "stops-killed-same", 2);
            unfinished(k, 1, key + said);
            const auto stored = k.go(arm, pool(2), one);
            check(stored.ok() && live.ok() && stored.value().message == later, "MG-5006: the stored answer gives the message of the live one: " + shown(stored));
        }
    }
    // --- interrupted cell: uncertain, skipped; rerun is attempt 2 with the same request
    {
        Runner r;
        r.run = root / "uncertain";
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions plan;
        plan.dryRun = true;
        (void)r.go(arm, pool(2), plan);
        const Json pin = readJson(r.run / "run.json");
        writeFile(r.run / "cells" / "001" / "attempt-1" / "record.json",
                  Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("sending")}, {"started_at", Json(r.clock - 100)},
                                  {"request_sha256", pin["cells"].asArray()[0]["request_sha256"]}}).dump());
        writeFile(r.run / "events.log", "2027-01-15T08:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
        auto res = r.go(arm, pool(2));
        check(res.ok() && res.value().exitCode == 3 && r.planted.sends == 1, "uncertain cell skipped, never resent");
        auto states = cellStates(r.run).value();
        check(states[0].state == "uncertain", "cell 1 is uncertain");
        RunOptions rr;
        rr.rerunCell = 1;
        rr.acceptUncertain = true;  // MG-4409
        auto rerun = r.go(arm, pool(2), rr);
        const Json a2 = readJson(r.run / "cells" / "001" / "attempt-2" / "record.json");
        check(rerun.ok() && a2["attempt"].asInt() == 2 && a2["request_sha256"] == pin["cells"].asArray()[0]["request_sha256"], "rerun is attempt 2 with the same request");
        check(fs::exists(r.run / "cells" / "001" / "attempt-1" / "record.json"), "attempt 1 kept");
        RunOptions none;
        none.rerunCell = 9;
        check(!r.go(arm, pool(2), none).ok(), "rerun of an unknown cell refused");
    }

    // --- MG-4409: a song whose last send has no known end is sent again only with the person's yes
    {
        const auto plant = [&](Runner& r, int songs, int cell) {  // a planned folder in which this song's first send never ended
            r.planted.answer = [](int) { return ok("x"); };
            RunOptions plan;
            plan.dryRun = true;
            (void)r.go(arm, pool(songs), plan);
            const fs::path file = r.run / "cells" / ("00" + std::to_string(cell)) / "attempt-1" / "record.json";
            writeFile(file, Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("sending")}, {"started_at", Json(r.clock - 100)},
                                            {"request_sha256", readJson(r.run / "run.json")["cells"].asArray()[std::size_t(cell - 1)]["request_sha256"]}}).dump());
            writeFile(r.run / "events.log", "2027-01-15T08:00:00Z\tstart\t" + std::to_string(cell) + "\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
            return file;
        };
        // The runner with a resolver that notes every call (a real one starts the program's version and help questions there).
        const auto rerunFirst = [&](Runner& r, bool accept, int& resolved, const std::function<void()>& atResolve = {}, const Liveness& live = {}) {
            for (const auto& c : pool(2)) r.planted.numberByText[cellRequestText(c).value()] = c.number;
            RunOptions o;
            o.runDir = r.run;
            o.programSha256 = kTestProgramSha256;
            o.clock = [&r] { return r.clock; };
            o.rerunCell = 1;
            o.acceptUncertain = accept;
            o.liveness = live;
            return runFactory(arm, pool(2), "pool-sha", [&](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
                ++resolved;
                if (atResolve) atResolve();
                return std::unique_ptr<Route>(new PlantedRoute(r.planted));
            }, o);
        };
        const auto accepted = [](const Runner& r) {  // the lines of the event log about an accepted second send
            std::string lines;
            std::istringstream log(readFile(r.run / "events.log"));
            for (std::string l; std::getline(log, l);)
                if (l.find("uncertain_accepted") != std::string::npos || l.find("paid_part_accepted") != std::string::npos) lines += l.substr(l.find('\t')) + "\n";
            return lines;
        };
        const auto isRefusal = [](const Result<RunResult>& r) {
            return !r.ok() && r.error().code == "factory.rerun_uncertain" &&
                   r.error().message == "the last send of cell 1 has no known end; the song may already have been paid for (or counted against your "
                                        "allowance). Nothing was sent now. Check the account first.";
        };
        {
            Runner r;
            r.run = root / "uncertain-asked";
            const fs::path first = plant(r, 2, 1);
            const std::string before = readFile(first);
            int resolved = 0;
            const auto no = rerunFirst(r, false, resolved);
            check(isRefusal(no), "MG-4409: an uncertain song is refused: " + (no.ok() ? no.value().state : no.error().code + " " + no.error().message));
            check(resolved == 0 && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "001" / "attempt-2") && !fs::exists(r.run / "runner.lock"),
                  "MG-4409: refused before any program is asked or started");
            check(!checkSecondPayment(r.run, 1, r.clock).ok() && checkSecondPayment(r.run, 2, r.clock).ok() && checkSecondPayment(r.run, 9, r.clock).ok(),
                  "MG-4409: only the uncertain song needs the yes, not one without a try or outside the plan");
            const auto yes = rerunFirst(r, true, resolved);
            check(yes.ok() && resolved == 1 && r.planted.sends == 1 && readJson(r.run / "cells" / "001" / "attempt-2" / "record.json")["state"].asString() == "replied" &&
                      readFile(first) == before,
                  "MG-4409: with the yes it is sent once, the first try unchanged");
            check(accepted(r) == "\tuncertain_accepted\t1\t1\tuncertain\tattempt 2\n", "MG-4409: the event log says that the second send was accepted: " + accepted(r));
            check(rerunFirst(r, true, resolved).ok() && r.planted.sends == 2 && accepted(r).find("attempt 3") == std::string::npos,
                  "MG-4409: a rerun of a song with an answer leaves no such line");
        }
        {  // a start that ends before the send leaves no line
            Runner r;
            r.run = root / "uncertain-paused";
            (void)plant(r, 2, 1);
            check(setFlag(r.run, "STOP", true).ok(), "MG-4409: the STOP file");
            int resolved = 0;
            (void)rerunFirst(r, true, resolved);
            check(r.planted.sends == 0 && accepted(r).empty(), "MG-4409: nothing sent, nothing noted as accepted: " + accepted(r));
        }
        {  // a record that can't be read is refused before this question, and the yes doesn't lift that (MG-4833)
            Runner r;
            r.run = root / "uncertain-unreadable";
            writeFile(plant(r, 2, 1), "{ cut");
            int resolved = 0;
            for (const bool yes : {false, true}) {
                const auto no = rerunFirst(r, yes, resolved);
                check(!no.ok() && no.error().code == "factory.safety_stop_unknown" && resolved == 0 && r.planted.sends == 0,
                      "MG-4409: an unreadable record is no question of money alone: " + (no.ok() ? no.value().state : no.error().code));
            }
        }
        {  // another runner is sending the song at the first look and has died at the second
            Runner r;
            r.run = root / "uncertain-dies";
            (void)plant(r, 2, 1);
            Liveness live;
            live.host = "here";
            live.alive = [](long long, const std::string&) { return true; };
            const fs::path lock = r.run / "runner.lock";
            const auto takeLock = [&] {
                writeFile(lock, Json(JsonObject{{"pid", Json(424242)}, {"start_time", Json("planted")}, {"host", Json("here")},
                                                {"heartbeat_at", Json(r.clock)}, {"epoch", Json(1)}, {"owner", Json("other")}}).dump());
            };
            takeLock();
            int resolved = 0;
            const auto busy = rerunFirst(r, false, resolved, {}, live);
            const auto busyToo = rerunFirst(r, true, resolved, {}, live);
            check(!busy.ok() && busy.error().code == "factory.runner_busy" && !busyToo.ok() && busyToo.error().code == "factory.runner_busy" && r.planted.sends == 0,
                  "MG-4409: beside a live runner the answer is as before, with and without the yes");
            const auto died = rerunFirst(r, false, resolved, [&] { fs::remove(lock); }, live);
            check(isRefusal(died) && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "001" / "attempt-2"),
                  "MG-4409: the second look, under the lock, refuses it: " + (died.ok() ? died.value().state : died.error().code));
        }
        for (const bool attended : {true, false}) {  // a batch never asks: it passes the uncertain song and sends the others
            Runner r;
            r.run = root / (attended ? "uncertain-batch" : "uncertain-batch-unattended");
            const fs::path first = plant(r, 3, 2);
            const std::string before = readFile(first);
            RunOptions o;
            o.attended = attended;
            const auto res = r.go(arm, pool(3), o);
            check(res.ok() && r.planted.sends == 2 && res.value().exitCode == 3 && readFile(first) == before && !fs::exists(first.parent_path().parent_path() / "attempt-2") &&
                      accepted(r).empty(),
                  "MG-4409: a batch goes on around an uncertain song as before: " + (res.ok() ? res.value().state : res.error().code));
        }

        // MG-5423: a usage limit stopped the song after an answer that is already paid for, or nobody can read whether one had come: the same yes
        const auto stop = [&](const fs::path& file, int answers, const std::vector<std::string>& files) {  // -1: a record without the number
            Json rec = readJson(file);
            rec["state"] = Json("refused");
            rec["class"] = Json("spend");
            rec["code"] = Json("cli.weekly_limit");
            rec["limit"] = Json(JsonObject{{"kind", Json("weekly")}});
            if (answers >= 0) rec["limit_answers"] = Json(static_cast<std::int64_t>(answers));
            JsonArray names;
            for (const auto& f : files) names.push_back(Json(f));
            if (!names.empty()) rec["limit_text"] = Json(JsonObject{{"files", Json(names)}});
            writeFile(file, rec.dump());
        };
        struct Stopped {
            const char* folder;
            int answers;
            std::vector<std::string> files;
            const char* message;
        };
        const std::vector<Stopped> paid = {
            {"paid-one", 1, {"reply-1.txt"},
             "cell 1 was stopped by the weekly usage limit after 1 answer had come. That answer is already paid for (or counted against your allowance). "
             "Its text is incomplete: reply-1.txt in cells/001/attempt-1. Nothing was sent now."},
            {"paid-three", 3, {"reply-1.txt", "reply-3.txt"},
             "cell 1 was stopped by the weekly usage limit after 3 answers had come. Those answers are already paid for (or counted against your allowance). "
             "Their text is incomplete: reply-1.txt, reply-3.txt in cells/001/attempt-1. Nothing was sent now."},
            {"paid-no-text", 2, {},
             "cell 1 was stopped by the weekly usage limit after 2 answers had come. Those answers are already paid for (or counted against your allowance). "
             "Nothing was sent now."},
            {"paid-unknown", -1, {},
             "cell 1 was stopped by the weekly usage limit, and it can't be read whether an answer had come before. A part of this song may already have "
             "been paid for (or counted against your allowance). Nothing was sent now. Check the account first."}};
        for (const Stopped& c : paid) {
            Runner r;
            r.run = root / c.folder;
            const fs::path first = plant(r, 2, 1);
            stop(first, c.answers, c.files);
            const std::string before = readFile(first), what = std::string("MG-5423 ") + c.folder + ": ";
            int resolved = 0;
            const auto no = rerunFirst(r, false, resolved);
            check(!no.ok() && no.error().code == "factory.rerun_paid_part" && no.error().message == c.message,
                  what + "refused, and the message names what was paid for: " + (no.ok() ? no.value().state : no.error().code + " " + no.error().message));
            check(resolved == 0 && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "001" / "attempt-2") && !fs::exists(r.run / "runner.lock") &&
                      !checkSecondPayment(r.run, 1, r.clock).ok() && limitNeedsYes(cellStates(r.run).value()[0]),
                  what + "refused before any program is asked or started");
            const auto yes = rerunFirst(r, true, resolved);
            check(yes.ok() && resolved == 1 && r.planted.sends == 1 && readJson(r.run / "cells" / "001" / "attempt-2" / "record.json")["state"].asString() == "replied" &&
                      readFile(first) == before,
                  what + "with the yes it is sent once, the first try unchanged");
            check(accepted(r) == "\tpaid_part_accepted\t1\t1\trefused\tattempt 2\n", what + "the event log says that the second payment was accepted: " + accepted(r));
        }
        // MG-4409 amendment 001: Claude Code's output holds a line that can't be read, or ended without a result, or with an error nobody knows.
        // The answer may be paid for: its texts are kept and named, and a rerun needs the yes. A failure with a known end needs none.
        for (const char* code : {"cli.malformed", "cli.uncertain", "cli.unknown_error", "cli.error_result"}) {
            Runner r;
            r.run = root / ("end-" + std::string(code).substr(4));
            const std::string what = std::string("MG-4409 ") + code + ": ";
            const bool known = std::string(code) == "cli.error_result", unknownClass = std::string(code) == "cli.unknown_error";
            r.planted.answer = [&](int n) {
                if (n > 1) return ok("x");
                SendOutcome x = failed(known || unknownClass ? FailureKind::ServerError : FailureKind::MalformedResponse, code, "planted");
                x.rawStream = R"({"type":"assistant","message":{"id":"a","model":"m","content":[{"type":"text","text":"SONG 1"}]}})" "\n"
                              R"({"type":"assistant","message":{"id":"b","model":"m","content":[]}})" "\n"
                              R"({"type":"assistant","message":{"id":"c","model":"m","content":[{"type":"text","text":"SONG 3"}]}})" "\n{\"type\":\"resu";
                return x;
            };
            check(r.go(arm, pool(1)).ok() && r.planted.sends == 1, what + "one send");
            const fs::path attempt = r.run / "cells" / "001" / "attempt-1";
            const std::string before = readFile(attempt / "record.json");
            const Json rec = readJson(attempt / "record.json");
            check(rec["state"].asString() == "failed" && rec["code"].asString() == code && rec["reply_sha256"].asString().empty(), what + "recorded under its own code, no song");
            if (!known) check(readFile(attempt / "reply-1.txt") == "SONG 1" && readFile(attempt / "reply-3.txt") == "SONG 3" && !fs::exists(attempt / "reply-2.txt"), what + "every text that came is kept");
            if (!known && !unknownClass)
                check(rec["kept_files"].size() == 2 && rec["kept_files"].asArray()[0].asString() == "reply-1.txt" && rec["kept_files"].asArray()[1].asString() == "reply-3.txt" &&
                          rec["next_action"].asString() == uncertainNextAction(1, {"reply-1.txt", "reply-3.txt"}, false),
                      what + "the texts are named before the rerun: " + rec["next_action"].asString());
            check(endNotKnown(cellStates(r.run).value()[0]) == !known && checkSecondPayment(r.run, 1, r.clock).ok() == known, what + "the yes is needed only when the end is not known");
            r.planted.answer = [](int) { return ok("x"); };
            RunOptions again;
            again.rerunCell = 1;
            const auto first = r.go(arm, pool(1), again);
            if (known) {
                check(first.ok() && r.planted.sends == 2 && accepted(r).empty(), what + "sent again without a yes, as before");
                continue;
            }
            check(isRefusal(first) && r.planted.sends == 1 && !fs::exists(r.run / "cells" / "001" / "attempt-2"),
                  what + "refused, nothing is sent: " + (first.ok() ? first.value().state : first.error().code + " " + first.error().message));
            again.acceptUncertain = true;
            check(r.go(arm, pool(1), again).ok() && r.planted.sends == 2 && readFile(attempt / "record.json") == before, what + "with the yes it is sent once, the first try unchanged");
            check(accepted(r) == "\tuncertain_accepted\t1\t1\tfailed\tattempt 2\n", what + "the event log says that the second send was accepted: " + accepted(r));
        }
        {  // refused before it answered: nothing was paid, so nothing is asked, and a yes that isn't needed leaves no line
            Runner r;
            r.run = root / "paid-nothing";
            stop(plant(r, 2, 1), 0, {});
            int resolved = 0;
            const auto res = rerunFirst(r, false, resolved);
            check(res.ok() && r.planted.sends == 1, "MG-5423: a song refused before any answer is sent again without a yes: " + (res.ok() ? res.value().state : res.error().code));
            check(rerunFirst(r, true, resolved).ok() && r.planted.sends == 2 && accepted(r).empty(), "MG-5423: no line for a yes that wasn't needed: " + accepted(r));
        }
        {  // the folder changes between the two looks
            Runner r;
            r.run = root / "paid-between";
            const fs::path first = plant(r, 2, 1);
            stop(first, 0, {});
            int resolved = 0;
            const auto res = rerunFirst(r, false, resolved, [&] { stop(first, 1, {}); });
            check(!res.ok() && res.error().code == "factory.rerun_paid_part" && resolved == 1 && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "001" / "attempt-2"),
                  "MG-5423: the second look, under the lock, refuses it: " + (res.ok() ? res.value().state : res.error().code));
        }
        {  // a batch never asks
            Runner r;
            r.run = root / "paid-batch";
            const fs::path first = plant(r, 3, 2);
            stop(first, 1, {"reply-1.txt"});
            const std::string before = readFile(first);
            const auto res = r.go(arm, pool(3), RunOptions{});
            check(res.ok() && r.planted.sends == 2 && res.value().exitCode == 3 && readFile(first) == before && accepted(r).empty() &&
                      res.value().message == "1 cell was stopped by a usage limit and stays open; `factory status` shows what to do",
                  "MG-5423: a batch goes on around such a song as before: " + (res.ok() ? res.value().message : res.error().code));
        }
    }

    // --- cap, pilot and release, frozen bytes
    {
        Runner r;
        r.run = root / "pilot";
        r.planted.answer = [](int) { return ok("x"); };
        RunOptions o;
        o.pilot = 2;
        o.jobs = 4;
        auto pilot = r.go(arm, pool(5), o);
        check(pilot.ok() && pilot.value().state == "waiting_for_release" && pilot.value().code == "factory.pilot_hold" && r.planted.sends == 2,
              "pilot of 2 sends 2 and waits for release");
        check(!releaseRun(r.run, "", r.clock).ok(), "release needs an author");
        check(releaseRun(r.run, "lead", r.clock).ok(), "release recorded");
        RunOptions cap;
        cap.capCells = 1;
        auto capped = r.go(arm, pool(5), cap);
        check(capped.ok() && capped.value().code == "factory.cap" && r.planted.sends == 3, "cap 1: one send, paused");
        writeFile(r.run / "cells" / "005" / "request.txt", "changed");
        auto changed = r.go(arm, pool(5));
        check(!changed.ok() && changed.error().code == "factory.request_changed", "changed frozen bytes refused before any send");
    }

    // --- mock route end to end with two-turn replies
    {
        writeFile(root / "mock2.json", R"({"schema":"mg.factory.mock/1","default":{"turns":["SONG \"a\"\nTEMPO 100\n","SECTION A\nEND OF SONG\n"]}})");
        Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock2.json")}});
        const Arm a = parseArm(j, root).value();
        RunOptions o;
        o.runDir = root / "mock";
        auto res = runFactory(a, pool(2), "p", [](const Arm& x, const fs::path&) { return makeMockRoute(x); }, o);
        check(res.ok() && res.value().state == "done", "mock route run done");
        const Json rec = readJson(o.runDir / "cells" / "001" / "attempt-1" / "record.json");
        check(rec["mock"].asBool() && rec["turns"].asInt() == 2 && rec["joined"]["seams"].asArray()[0]["kind"].asString() == "line_end",
              "two-turn mock reply flagged and joined at a line end");
        check(readFile(o.runDir / "cells" / "001" / "attempt-1" / "joined.txt") == "SONG \"a\"\nTEMPO 100\nSECTION A\nEND OF SONG\n", "joined text");
        // MG-3912: the reader of the song (import, post, studio) warns about a join that no person has accepted
        const std::string notYet = " of joined.txt, not yet accepted by a person";
        const auto atEnd = songText(o.runDir / "cells" / "001" / "attempt-1", rec);
        check(atEnd.ok() && atEnd.value().warnings == std::vector<std::string>{"joined at a line end after line 2" + notYet}, "a join at a line end warns");
        auto planted = [&](const char* folder, const std::string& text, const std::string& last, const char* kind, const std::string& note) {
            const fs::path at = root / folder;
            writeFile(at / "joined.txt", text);
            writeFile(at / "reply.txt", last);
            Json r(JsonObject{{"turns", Json(2)}, {"reply_sha256", Json(sha256Hex(last))}});
            r["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", Json(sha256Hex(text))},
                                          {"seams", Json(JsonArray{Json(JsonObject{{"kind", Json(kind)}, {"note", Json(note)}})})}});
            const auto t = songText(at, r);
            return t.ok() ? t.value().warnings : std::vector<std::string>{t.error().code};
        };
        const std::string twice = "SONG \"a\"\nBAR 1\nBAR 1\nEND OF SONG\n", endNote = "joined at a line end; last line before it: BAR 1";
        check(planted("seam1", twice, "END OF SONG\n", "line_end", endNote) == std::vector<std::string>{"joined at a line end after line 3" + notYet},
              "a line that stands there twice: the last reply shows which one");
        check(planted("seam2", twice, "another text\n", "line_end", endNote) == std::vector<std::string>{"joined at a line end after the line \"BAR 1\"" + notYet},
              "a line that stands there twice and no last reply to tell: quoted, no number is guessed");
        check(planted("seam3", twice, "SONG\n", "cut_line", "a line cut in two was joined: END OF SONG") == std::vector<std::string>{"joined inside line 4" + notYet},
              "a join inside a line warns");
        // the words tell who accepted the join: the BAR rule or a person
        Json byRule(JsonObject{{"turns", Json(2)}, {"reply_sha256", Json(sha256Hex(std::string("END OF SONG\n")))}});
        byRule["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", Json(sha256Hex(twice))}, {"bar_rule", Json(true)},
                                           {"seams", Json(JsonArray{Json(JsonObject{{"kind", Json("line_end")}, {"note", Json("joined at a line end")}, {"line", Json(3)}})})}});
        auto words = [&] {
            const auto t = songText(root / "seam1", byRule);
            return t.ok() && t.value().warnings.size() == 1 ? t.value().warnings[0] : std::string("none");
        };
        check(words() == "joined at a line end after line 2 of joined.txt, accepted by the BAR rule, not by a person", "accepted by the BAR rule: " + words());
        byRule["joined"]["accepted_by"] = Json("Tester");
        byRule["joined"]["seams"] = Json(JsonArray{Json(JsonObject{{"kind", Json("accepted")}, {"note", Json("a <<SEAM>> b")}, {"line", Json(3)}})});
        check(words() == "joined at line 3 of joined.txt, accepted by Tester", "accepted by a person: " + words());
        check(planted("seam4", twice, "SONG\n", "repeat", "1 repeated lines taken out") ==
                  std::vector<std::string>{"1 repeated lines taken out by an older rule, a bar can be missing" + notYet},
              "a repeat that an older rule took out warns");
        byRule["joined"]["accepted_by"] = Json("");
        byRule["joined"]["seams"] = Json(JsonArray{Json(JsonObject{{"kind", Json("repeat")}, {"note", Json("2 repeated lines taken out")}, {"line", Json(3)}, {"removed", Json("BAR 1\nkick X...")}})});
        check(words() == "repeated lines taken out before line 3 of joined.txt, accepted by the BAR rule, not by a person: BAR 1 / kick X...", "a repeat warns with its lines: " + words());
        writeFile(root / "one" / "reply.txt", twice);
        const auto one = songText(root / "one", Json(JsonObject{{"turns", Json(1)}, {"reply_sha256", Json(sha256Hex(twice))}}));
        check(one.ok() && one.value().warnings.empty() && !one.value().severalReplies, "a song in one reply gives no warning");
        // eng-r8-assessment §3: mg.factory.attempt/1 field names
        check(rec["schema"].asString() == "mg.factory.attempt/1" && rec["purpose"].asString() == "dev" &&
                  rec["route_assigned"].asString() == "mock" && rec["route_actual"].asString() == "mock" && rec["route_match"].asBool() &&
                  rec["song_id"].asString() == a.label + ":1",
              "attempt record: schema, purpose, assigned and actual route");
        check(rec["actor"].asString().rfind("tool:midigenesis-factory@", 0) == 0 && rec["joined"]["actor"] == rec["actor"],
              "an actor on the record and on the join");
        check(rec["consent_receipt_id"].asString() == "none" && rec["budget"]["receipt_id"].asString() == "none" &&
                  rec["budget"]["usage_source"].asString() == "none",
              "mock: no consent or budget receipt");
        RunOptions s2;
        s2.runDir = root / "smoke";
        s2.purpose = "smoke";
        (void)runFactory(a, pool(1), "p", [](const Arm& x, const fs::path&) { return makeMockRoute(x); }, s2);
        check(readJson(s2.runDir / "cells" / "001" / "attempt-1" / "record.json")["purpose"].asString() == "smoke" &&
                  readJson(s2.runDir / "run.json")["purpose"].asString() == "smoke",
              "purpose pinned in the plan and recorded");
        RunOptions s3;
        s3.runDir = root / "badpurpose";
        s3.purpose = "real";
        auto bp = runFactory(a, pool(1), "p", [](const Arm& x, const fs::path&) { return makeMockRoute(x); }, s3);
        check(!bp.ok() && bp.error().code == "factory.purpose", "unknown purpose refused");

        // MG-3771: run-id.json once at planning; run_id and the build block in every attempt; --gate-ref marks it gated.
        const std::string idText = readFile(o.runDir / kRunIdFile);
        const Json id = readJson(o.runDir / kRunIdFile);
        const std::string runId = id["run_id"].asString();
        check(id["schema"].asString() == kRunIdSchema && runId.rfind("run-", 0) == 0 && runId.size() == 4 + 16 + 1 + 12 + 1 + 16 &&
                  runId.substr(21, 13) == a.label.substr(0, 12) + "-" && runId.find_first_not_of("0123456789abcdef", 34) == std::string::npos && id["created_utc"].asString().size() == 20,
              "run-id.json: schema, run-<time>-<label prefix>-<16 random hex digits>, created_utc");
        check(rec["run_id"].asString() == runId, "the attempt carries the run id");
        const Json& b = rec["build"];
        check(!b["version"].asString().empty() && !b["commit"].asString().empty() && b["binary_sha256"].asString() == o.programSha256 &&
                  b["gated"].isBool() && !b["gated"].asBool(true) && !b.contains("gate_ref"),
              "the attempt's build block: version, commit, binary, not gated without --gate-ref");
        RunOptions again;
        again.runDir = o.runDir;
        again.rerunCell = 1;
        again.gateRef = "gate MG-1 run X";
        auto rr = runFactory(a, pool(2), "p", [](const Arm& x, const fs::path&) { return makeMockRoute(x); }, again);
        check(rr.ok() && readFile(o.runDir / kRunIdFile) == idText, "a later run keeps run-id.json unchanged");
        const Json r2 = readJson(o.runDir / "cells" / "001" / "attempt-2" / "record.json");
        check(r2["build"]["gated"].asBool(false) && r2["build"]["gate_ref"].asString() == "gate MG-1 run X" && r2["run_id"].asString() == runId,
              "with a gate ref the build is recorded gated, with its ref");
        // An older folder (planned before run-id.json existed) gets none and its attempts carry no run id.
        fs::remove(s2.runDir / kRunIdFile);
        RunOptions older;
        older.runDir = s2.runDir;
        older.rerunCell = 1;
        (void)runFactory(a, pool(1), "p", [](const Arm& x, const fs::path&) { return makeMockRoute(x); }, older);
        check(!fs::exists(s2.runDir / kRunIdFile) && fs::exists(s2.runDir / "cells" / "001" / "attempt-2" / "record.json") &&
                  !readJson(s2.runDir / "cells" / "001" / "attempt-2" / "record.json").contains("run_id"),
              "an older folder gets no run-id.json and no run_id");
    }

    // --- MG-3668: jobs 12 with a usage source giving a fresh reading per start; a 96% plant after 4 starts
    {
        Runner r;
        r.run = root / "jobs12";
        r.planted.subscription = true;
        r.planted.delayMs = 20;
        r.planted.gather = 12;  // each send holds until 12 are in flight: a load-proof overlap, no wall-clock window
        r.planted.answer = [](int) { return ok("x"); };
        std::atomic<std::int64_t> t{1800000000};
        std::atomic<int> readings{0};
        int plantAfter = 1000;
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(sideBySide, pool(12), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 12;
        o.clock = [&t] { return ++t; };
        o.usage = [&]() -> std::optional<UsageReading> {
            const int n = ++readings;
            return UsageReading{n > plantAfter ? 96.0 : 10.0, 20.0, ++t, "planted"};
        };
        auto res = r.go(sideBySide, pool(12), o);
        check(res.ok() && res.value().state == "done" && r.planted.peak == 12, "jobs 12 with a fresh reading per start: 12 in flight");
        {
            const Json rec = readJson(r.run / "cells" / "003" / "attempt-1" / "record.json");
            check(rec["budget"]["usage_source"].asString() == "planted" && rec["budget"]["settled"].asBool() && rec["budget"]["receipt_id"].asString().rfind("usage:", 0) == 0 &&
                      rec["budget"]["usage_before"]["five_hour_percent"].asDouble() == 10.0 &&
                      rec["consent_receipt_id"].asString().rfind("consent:", 0) == 0,
                  "budget receipt names the reading the send went on; consent receipt names consent.json");
        }
        Runner q;
        q.run = root / "plant96";
        q.planted.subscription = true;
        // The usage source is also read after each send (to settle its budget). Hold the first sends until 4 are in
        // flight, so the first 4 readings are the 4 start readings on a loaded runner too (CI saw 3 starts otherwise).
        q.planted.gather = 4;
        q.planted.answer = [](int) { return ok("x"); };
        auto planned2 = q.go(sideBySide, pool(12), plan);
        (void)writeConsent(q.run, planned2.value().planSha256, q.clock, kTestProgramSha256);
        readings = 0;
        plantAfter = 4;
        auto paused = q.go(sideBySide, pool(12), o);
        check(paused.ok() && paused.value().code == "cli.usage.five_hour_pause" && q.planted.sends == 4, "96% after 4 starts: 0 further starts");
        RunOptions bad;
        bad.jobs = 17;
        check(!q.go(arm, pool(12), bad).ok(), "jobs 17 refused");
    }

    // --- MG-3668: classes, run effects and next actions
    {
        Runner r;
        r.run = root / "classes";
        r.planted.answer = [](int n) {
            if (n == 1) {
                SendOutcome o = ok("I can't help with that.");
                o.response.stopReason = StopReason::Refusal;
                return o;
            }
            if (n == 2) return failed(FailureKind::MalformedResponse, "cli.malformed", "no result event");
            if (n == 3) return failed(FailureKind::Timeout, "cli.timeout", "the CLI run passed its wall-clock limit");
            if (n == 4) return ok("");
            if (n == 5) return failed(FailureKind::ServerError, "cli.error_result", "error");
            return ok("x");
        };
        RunOptions o;
        o.jobs = 1;
        auto res = r.go(arm, pool(6), o);
        auto rec = [&](int n) { return readJson(r.run / "cells" / ("00" + std::to_string(n)) / "attempt-1" / "record.json"); };
        check(res.ok() && r.planted.sends == 6, "no class stops the run except spend and rate limit");
        check(rec(1)["class"].asString() == "refused_by_model" && rec(1)["state"].asString() == "held" &&
                  rec(1)["next_action"].asString() == "write the brief differently in a new plan, or leave this song out",
              "model refusal: held, a new plan or without the song");
        check(rec(2)["class"].asString() == "malformed" && rec(2)["state"].asString() == "failed", "malformed: failed");
        check(rec(3)["class"].asString() == "timeout" && rec(3)["state"].asString() == "uncertain", "timeout: uncertain");
        check(rec(4)["class"].asString() == "malformed", "empty reply: malformed");
        check(rec(5)["class"].asString() == "other" && rec(6)["class"].asString() == "ok", "other and ok");
        r.planted.sends = 0;
        (void)r.go(arm, pool(6), o);
        check(r.planted.sends == 0, "a timed-out or failed cell is not resent without factory rerun");
        auto st = runStatus(r.run).value();
        check(st["cells"].asArray()[2]["class"].asString() == "timeout" &&
                  st["cells"].asArray()[2]["next_action"].asString().find("factory rerun --cell 3") != std::string::npos,
              "status shows class and next action");
        Json w(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")},
                          {"wall_limit_s", Json(59)}});
        check(!parseArm(w, root).ok(), "wall limit 59 refused");
        w["wall_limit_s"] = Json(120);
        check(parseArm(w, root).ok() && parseArm(w, root).value().wallLimitS == 120 && parseArm(w, root).value().label != arm.label,
              "wall limit in the label");
    }

    // --- MG-3912: a reply cut off at the output limit is held, with or without text; it is never a finished song
    {
        Runner r;
        r.run = root / "truncated";
        r.planted.answer = [](int n) {
            SendOutcome o = ok(n == 2 ? "" : "SONG \"half\"");
            if (n == 1 || n == 2) o.response.stopReason = StopReason::MaxTokens;
            if (n == 3) o.response.stopReason = StopReason::ContextWindowExceeded;
            if (n == 3) o.turns = {"SONG \"first\"", "SONG \"half\""};
            if (n == 4) o.response.stopReason = StopReason::EndTurn;
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        auto res = r.go(arm, pool(4), o);
        auto dir = [&](int n) { return r.run / "cells" / ("00" + std::to_string(n)) / "attempt-1"; };
        check(res.ok() && r.planted.sends == 4 && res.value().state != "stopped", "a cut-off reply does not stop the run");
        for (int n = 1; n <= 3; ++n) {
            const Json rec = readJson(dir(n) / "record.json");
            const std::string cell = "cut-off cell " + std::to_string(n);
            check(rec["state"].asString() == "held" && rec["class"].asString() == "truncated" &&
                      rec["code"].asString() == "factory.reply_truncated" && rec["bench"]["state"].asString() == "stopped" &&
                      rec["next_action"].asString().find("factory rerun --cell " + std::to_string(n)) != std::string::npos &&
                      rec["stop_reason"].asString() == stopReasonName(n == 3 ? StopReason::ContextWindowExceeded : StopReason::MaxTokens) &&
                      !rec.contains("joined"),
                  cell + ": held, named, not done, stop reason kept, not joined");
            const bool text = n != 2;
            check(rec.contains("reply_sha256") == text && fs::exists(dir(n) / "reply.txt") == text &&
                      (!text || rec["reply_sha256"].asString() == sha256Hex("SONG \"half\"")),
                  cell + ": the text is kept when there is any");
        }
        const Json whole = readJson(dir(4) / "record.json");
        check(whole["state"].asString() == "replied" && whole["class"].asString() == "ok" && !whole.contains("failure"), "a finished reply is as before");
        r.planted.sends = 0;
        (void)r.go(arm, pool(4), o);
        check(r.planted.sends == 0, "a cut-off cell is not sent again without factory rerun");
        o.rerunCell = 1;
        (void)r.go(arm, pool(4), o);
        check(r.planted.sends == 1, "factory rerun sends it once");
    }

    // --- MG-4619 FR-010: Claude Code reported no stop reason on any line and the song has no END OF SONG line: held as truncated;
    // its twin with the end line is a reply as before. Planted fault P10: the rule dropped.
    {
        Runner r;
        r.run = root / "no-stop";
        const std::string cut = "SONG \"cut\"\nTEMPO 100\n", whole = "SONG \"whole\"\nTEMPO 100\nEND OF SONG\n";
        r.planted.answer = [&](int n) {
            const std::string& text = n == 1 ? cut : whole;
            SendOutcome o = ok(text);
            o.rawStream = std::string(R"({"type":"system","subtype":"init","session_id":"s","model":"claude-opus-5-5","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none"})" "\n") +
                          R"({"type":"assistant","message":{"id":"m1","model":"claude-opus-5-5","content":[)" + Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump() + "]}}\n" +
                          R"({"type":"result","subtype":"success","is_error":false,"num_turns":1,"result":)" + Json(text).dump() + R"(,"usage":{"output_tokens":9}})" "\n";
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        auto res = r.go(arm, pool(2), o);
        check(res.ok() && r.planted.sends == 2, "MG-4619: the run sends both cells");
        const Json held = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(held["class"].asString() == "truncated" && held["state"].asString() == "held" &&
                  held["next_action"].asString() == "factory rerun --cell 1",  // MG-4619 T6 waits for the owner's yes
              "MG-4619: no stop reported and no END OF SONG: held as truncated (" + held["class"].asString() + ", " + held["next_action"].asString() + ")");
        const Json kept = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        check(kept["class"].asString() == "ok" && kept["state"].asString() == "replied", "MG-4619: no stop reported with END OF SONG: a reply as before");
    }

    // --- MG-3912, MG-3930: a file of a paid reply cannot be stored (a folder stands where the file must go)
    for (const std::string blocked : {"reply.txt", "joined.txt", "stream.jsonl"}) {
        Runner r;
        r.run = root / ("unsaved-" + blocked);
        r.planted.answer = [&](int) {
            SendOutcome o = ok("TEMPO 100\nEND OF SONG\n");
            if (blocked == "joined.txt") o.turns = {"SONG \"x\"\n", "TEMPO 100\nEND OF SONG\n"};
            if (blocked == "stream.jsonl") {
                StreamFacts facts;
                facts.replies = {StreamReply{"a", "TEMPO 100\nEND OF SONG\n", "end_turn", 5, false}};
                o.facts = facts;
                o.streamUnsaved = true;
            }
            return o;
        };
        r.planted.onFolder = [&](const fs::path& dir) { fs::create_directories(dir / blocked / "in-the-way"); };
        RunOptions one;
        one.jobs = 1;
        const auto res = r.go(mockArm(root), pool(2), one);
        const Json rec = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "held" && rec["code"].asString() == "factory.reply_unsaved" && rec["bench"]["state"].asString() == "stopped",
              blocked + " cannot be stored: held, never replied");
        check(rec["unsaved"].size() == 1 && rec["unsaved"].asArray()[0]["file"].asString() == blocked, blocked + " is named in the record");
        const Json& lost = rec["unsaved"].asArray()[0];
        const std::string text = blocked == "stream.jsonl" ? lost["replies"].asArray()[0].asString() : lost["text"].asString();
        const std::string sha = blocked == "joined.txt" ? rec["joined"]["sha256"].asString() : rec["reply_sha256"].asString();
        check(!text.empty() && sha256Hex(text) == sha, blocked + ": its text is in the record and has the right hash");
        check(res.ok() && res.value().state == "stopped" && res.value().code == "factory.reply_unsaved" && res.value().exitCode == 5 && r.planted.sends == 1,
              blocked + ": the run stops before the next send");
        check(completion(r.run).value().delivered == 0, blocked + ": the song does not count as finished");
        r.planted.onFolder = nullptr;
        r.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
        const auto later = r.go(mockArm(root), pool(2), one);
        check(later.ok() && r.planted.sends == 2 && !fs::exists(r.run / "cells" / "001" / "attempt-2"), blocked + ": a later run sends only the song that was never sent");
        check(!readJson(r.run / "cells" / "002" / "attempt-1" / "record.json").contains("unsaved"), "a stored song has no new field");
    }
    {  // MG-3912 FR-015: the file of one reply of a continued answer
        Runner r;
        r.run = root / "unsaved-reply-1";
        r.planted.answer = [](int) {
            SendOutcome o = ok("END OF SONG\n");
            StreamFacts facts;
            facts.replies = {StreamReply{"a", "SONG \"x\"\n", "max_tokens", 5, false}, StreamReply{"b", "END OF SONG\n", "end_turn", 5, false}};
            o.facts = facts;
            return o;
        };
        r.planted.onFolder = [](const fs::path& dir) { fs::create_directories(dir / "reply-1.txt" / "in-the-way"); };
        RunOptions one;
        one.jobs = 1;
        const auto res = r.go(mockArm(root), pool(2), one);
        const Json rec = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(rec["code"].asString() == "factory.reply_unsaved" && rec["unsaved"].size() == 1 && rec["unsaved"].asArray()[0]["file"].asString() == "reply-1.txt" &&
                  rec["unsaved"].asArray()[0]["text"].asString() == "SONG \"x\"\n" && res.ok() && res.value().state == "stopped" && r.planted.sends == 1,
              "a reply's own file that cannot be stored is named, with its text");
    }
    {  // MG-3930 FR-007: the reader behind the studio's "open" names a file that is missing or was changed
        Runner r;
        r.run = root / "older-folder";
        r.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
        (void)r.go(mockArm(root), pool(1));
        const fs::path dir = r.run / "cells" / "001" / "attempt-1";
        const Json rec = readJson(dir / "record.json");
        check(songText(dir, rec).ok(), "a stored song opens");
        writeFile(dir / "reply.txt", "SONG \"y\"\n");
        const auto changed = songText(dir, rec);
        fs::remove(dir / "reply.txt");
        const auto missing = songText(dir, rec);
        check(!changed.ok() && changed.error().message.find("reply.txt") != std::string::npos, "a changed reply.txt is refused by name");
        check(!missing.ok() && missing.error().message.find("reply.txt") != std::string::npos, "a missing reply.txt is refused by name");
    }
    {  // two jobs: the send under way finishes and is stored; no third one starts
        Runner r;
        r.run = root / "unsaved-two";
        r.planted.gather = 2;
        r.planted.answer = [&r](int n) {  // cell 2 answers only after cell 1 could not be stored
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
            while (n == 2 && readFile(r.run / "events.log").find("factory.reply_unsaved") == std::string::npos && std::chrono::steady_clock::now() < until)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            return ok("SONG \"x\"\nEND OF SONG\n");
        };
        r.planted.onFolder = [](const fs::path& dir) {
            if (dir.parent_path().filename() == "001") fs::create_directories(dir / "reply.txt" / "in-the-way");
        };
        RunOptions two;
        two.jobs = 2;
        const auto res = r.go(mockArm(root), pool(4), two);
        check(res.ok() && res.value().code == "factory.reply_unsaved" && r.planted.sends == 2 &&
                  readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied" &&
                  !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "two jobs: the other send is stored and the run stops");
    }
    {  // a failed call keeps its own state and code, and the run stops all the same
        Runner r;
        r.run = root / "unsaved-failed";
        r.planted.answer = [](int) {
            SendOutcome o = failed(FailureKind::Timeout, "cli.timeout", "planted");
            o.streamUnsaved = true;
            return o;
        };
        RunOptions one;
        one.jobs = 1;
        const auto res = r.go(mockArm(root), pool(2), one);
        const Json rec = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "uncertain" && rec["code"].asString() == "cli.timeout" && rec["unsaved"].size() == 1 && r.planted.sends == 1 &&
                  res.ok() && res.value().code == "factory.reply_unsaved",
              "a timed-out call stays uncertain; the run stops");
    }

    // --- MG-4562: on a subscription route with two jobs, the stop of a reply that could not be stored comes before the slow
    // after-send usage reading of that cell, so no other job starts a send meanwhile (MG-3930 FR-003 with several jobs).
    // Usage reads: #1 and #2 gate cells 1 and 2 (both are in flight at once); cell 2 answers only once cell 1's after-send
    // reading (#3) has started; that reading is held until a gate asks again (#5) or 5 s pass, so with the late stop of
    // before, cell 2's job reaches its next gate while cell 1's reading is still held and starts cell 3.
    for (const std::string blocked : {"stream.jsonl", "reply.txt"}) {
        Runner r;
        r.run = root / ("unsaved-slow-read-" + blocked);
        r.planted.subscription = true;
        r.planted.gather = 2;
        std::atomic<int> reads{0};
        std::atomic<bool> cell1ReadStarted{false}, eventBeforeReadEnd{false}, gateAskedAgain{false};
        std::atomic<std::int64_t> t{1800000000};
        r.planted.answer = [&](int n) {
            if (n == 2) {
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(30);
                while (!cell1ReadStarted && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
            if (n == 1 && blocked == "stream.jsonl") {
                StreamFacts facts;
                facts.replies = {StreamReply{"a", "SONG \"x\"\nEND OF SONG\n", "end_turn", 5, false}};
                o.facts = facts;
                o.streamUnsaved = true;
            }
            return o;
        };
        r.planted.onFolder = [&](const fs::path& dir) {
            if (blocked == "reply.txt" && dir.parent_path().filename() == "001") fs::create_directories(dir / "reply.txt" / "in-the-way");
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(sideBySide, pool(4), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 2;
        o.clock = [&t] { return ++t; };
        o.usage = [&]() -> std::optional<UsageReading> {
            const int k = ++reads;
            if (k == 3) {  // cell 1's after-send reading: slow
                cell1ReadStarted = true;
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                while (!gateAskedAgain && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                eventBeforeReadEnd = readFile(r.run / "events.log").find("\treply_unsaved\t1\t1\tstopped\t" + blocked) != std::string::npos;
            }
            if (k >= 5) gateAskedAgain = true;
            return UsageReading{10.0, 20.0, ++t, "planted"};
        };
        const auto res = r.go(sideBySide, pool(4), o);
        const Json rec1 = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(res.ok() && res.value().code == "factory.reply_unsaved" && res.value().exitCode == 5 && r.planted.sends == 2 &&
                  !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "MG-4562 (" + blocked + "): two jobs and a slow after-send reading: 2 sends, cell 3 never started (sends " +
                  std::to_string(r.planted.sends.load()) + ", code " + (res.ok() ? res.value().code : std::string("error")) + ")");
        check(readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied",
              "MG-4562 (" + blocked + "): the send under way is stored (FR-003)");
        check(rec1["state"].asString() == "held" && rec1["code"].asString() == "factory.reply_unsaved" && rec1["unsaved"].size() == 1 &&
                  rec1["budget"]["settled"].asBool(false),
              "MG-4562 (" + blocked + "): cell 1 is held with its text, and its receipt is settled after the stop (FR-007)");
        check(eventBeforeReadEnd, "MG-4562 (" + blocked + "): the reply_unsaved event is in events.log before cell 1's after-send reading ends (FR-004)");
        const std::string events = readFile(r.run / "events.log");
        const auto stopAt = events.find("\treply_unsaved\t1\t1\t"), endAt = events.find("\tend\t1\t1\t");
        check(stopAt != std::string::npos && endAt != std::string::npos && stopAt < endAt && events.find("\tstart\t3\t") == std::string::npos,
              "MG-4562 (" + blocked + "): the event comes before cell 1's end line; no start of cell 3 after it");
    }
    // --- MG-4562 (outside read of 2026-12-25): the reason to stop comes while another job is inside its usage reading BEFORE a send.
    // That job holds the start lock, so the stop itself has to wait; the song after the reading must not be sent all the same.
    // Usage reads: #1 and #2 before songs 1 and 2, #3 after song 2, #4 before song 3. Song 1 answers once #4 has begun; #4 ends once
    // song 1's reason to stop is known. No sleeps: each side waits for the other's signal.
    for (const std::string why : {"stream.jsonl", "reply.txt", "cli.weekly_limit", "usage_after"}) {
        Runner r;
        r.run = root / ("stop-during-gate-read-" + why);
        r.planted.subscription = true;
        r.planted.gather = 2;
        std::atomic<int> reads{0};
        std::atomic<std::int64_t> t{1800000000};
        std::atomic<bool> sawRead{false}, sawStop{false};
        Signal gateReads, stopKnown;
        r.planted.answer = [&](int n) {
            if (n == 1) sawRead = gateReads.wait();
            if (n == 1 && why == "cli.weekly_limit") return failed(FailureKind::SpendLimit, why, "planted weekly");
            SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
            o.streamUnsaved = n == 1 && why == "stream.jsonl";
            return o;
        };
        r.planted.onFolder = [&](const fs::path& dir) {
            if (why == "reply.txt" && dir.parent_path().filename() == "001") fs::create_directories(dir / "reply.txt" / "in-the-way");
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(sideBySide, pool(4), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 2;
        o.clock = [&t] { return ++t; };
        o.onStopComing = [&](const std::string& what) {
            if (what == why) stopKnown.set();
        };
        o.usage = [&]() -> std::optional<UsageReading> {
            const int k = ++reads;
            if (k == 4) {
                gateReads.set();
                sawStop = stopKnown.wait();
            }
            if (k == 5 && why == "usage_after") return std::nullopt;
            return UsageReading{10.0, 20.0, ++t, "planted"};
        };
        // song 1's own reading after the send comes while #4 is held: for "usage_after" it is the one that gives no figures
        const auto res = r.go(sideBySide, pool(4), o);
        const std::string code = why == "cli.weekly_limit" ? "factory.weekly_limit" : why == "usage_after" ? "factory.usage_unsettled" : "factory.reply_unsaved";
        check(sawRead && sawStop, "MG-4562 (" + why + "): the rig held the reading before song 3 until song 1's reason to stop was known");
        check(r.planted.sends == 2 && !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "MG-4562 (" + why + "): 2 sends, song 3 never started (sends " + std::to_string(r.planted.sends.load()) + ")");
        check(res.ok() && res.value().code == code && res.value().exitCode == (why == "usage_after" ? 4 : 5),
              "MG-4562 (" + why + "): the run ends with " + code + " (" + (res.ok() ? res.value().code : std::string("error")) + ")");
        check(readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "replied", "MG-4562 (" + why + "): song 2 is stored");
        check(readFile(r.run / "events.log").find("\tstart\t3\t") == std::string::npos, "MG-4562 (" + why + "): no start of song 3 in events.log");
    }
    // The same reading, one job: STOP, PAUSE or Offline set, or the consent withdrawn, while it runs. Nothing is booked, nothing is sent.
    for (const std::string why : {"STOP", "PAUSE", "offline", "consent"}) {
        Runner r;
        r.run = root / ("set-during-gate-read-" + why);
        r.planted.subscription = true;
        r.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
        std::atomic<bool> off{false};
        r.planted.hold = [&]() -> std::optional<Error> {
            if (!off) return std::nullopt;
            return Error{"net.offline", "networking is off"};
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(2), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 1;
        o.usage = [&]() -> std::optional<UsageReading> {
            if (why == "offline") off = true;
            else if (why == "consent") fs::remove(r.run / "consent.json");
            else writeFile(r.run / why, "");
            return UsageReading{10.0, 20.0, r.clock, "planted"};
        };
        const auto res = r.go(arm, pool(2), o);
        const std::string code = why == "STOP" ? "factory.stop_file" : why == "PAUSE" ? "factory.pause_file" : why == "consent" ? "consent.stale" : "net.offline";
        check(res.ok() && res.value().code == code && r.planted.sends == 0 && !fs::exists(r.run / "cells" / "001" / "attempt-1"),
              "MG-4562: " + why + " set while the usage is read: nothing booked or sent (" + (res.ok() ? res.value().code : std::string("error")) + ", sends " +
                  std::to_string(r.planted.sends.load()) + ")");
    }
    // The way from the booking to the start: song 3 is booked and its program is being checked when song 1 cannot be stored.
    {
        Runner r;
        r.run = root / "stop-before-start";
        r.planted.gather = 2;
        Signal checking, stopKnown;
        r.planted.beforeStart = [&](int n) {
            if (n != 3) return;
            checking.set();
            (void)stopKnown.wait();
        };
        r.planted.answer = [&](int n) {
            if (n == 1) (void)checking.wait();
            SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
            o.streamUnsaved = n == 1;
            return o;
        };
        RunOptions o;
        o.jobs = 2;
        o.onStopComing = [&](const std::string&) { stopKnown.set(); };
        const auto res = r.go(mockArm(root), pool(4), o);
        const Json rec = readJson(r.run / "cells" / "003" / "attempt-1" / "record.json");
        check(r.planted.sends == 2 && r.planted.refusedLate == 1 && res.ok() && res.value().code == "factory.reply_unsaved" && res.value().exitCode == 5,
              "MG-4562: the stop comes between the booking and the start: song 3's program never starts (sends " + std::to_string(r.planted.sends.load()) + ")");
        check(rec["state"].asString() == "refused" && rec["code"].asString() == kRunStoppingCode && rec["class"].asString() == "run_stopping" &&
                  rec["next_action"].asString().find("nothing was sent; read why the run stopped, then factory rerun --cell 3") == 0,
              "MG-4562: song 3 is refused by name, not failed or uncertain: " + rec["next_action"].asString());
        check(!fs::exists(r.run / "cells" / "004" / "attempt-1"), "MG-4562: song 4 is untouched");
    }
    for (const std::string why : {"STOP", "PAUSE"}) {  // set while song 1's program is being checked: it never starts
        Runner r;
        r.run = root / ("flag-before-start-" + why);
        r.planted.subscription = true;
        r.planted.beforeStart = [&](int) { writeFile(r.run / why, ""); };
        r.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(2), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 1;
        o.usage = [&]() -> std::optional<UsageReading> { return UsageReading{10.0, 20.0, r.clock, "planted"}; };
        const auto res = r.go(arm, pool(2), o);
        check(res.ok() && res.value().code == (why == "STOP" ? "factory.stop_file" : "factory.pause_file") && r.planted.sends == 0 && r.planted.refusedLate == 1 &&
                  !fs::exists(r.run / "cells" / "002" / "attempt-1"),
              "MG-4562: " + why + " during the check of the program: 0 sends (" + (res.ok() ? res.value().code : std::string("error")) + ")");
    }
    // MG-4562 FR-009: the same while the program of the LAST song is being checked. No later song asks for the reason, so the run itself must
    // keep it. NOT: a last song that is refused for a reason of its own leaves the run at factory.uncertain, exit 3.
    for (const std::string why : {"STOP", "PAUSE", "consent", "own-reason"}) {
        Runner r;
        r.run = root / ("last-song-before-start-" + why);
        r.planted.subscription = true;
        r.planted.beforeStart = [&](int n) {
            if (n != 2 || why == "own-reason") return;
            if (why == "consent") fs::remove(r.run / "consent.json");
            else writeFile(r.run / why, "");
        };
        r.planted.answer = [&](int n) {
            return n == 2 ? failed(FailureKind::InvalidRequest, "cli.prompt_too_long", "planted refusal")  /* MG-5006: a code that no rule names would stop the run */ : ok("SONG \"x\"\nEND OF SONG\n");
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(2), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 1;
        o.usage = [&]() -> std::optional<UsageReading> { return UsageReading{10.0, 20.0, r.clock, "planted"}; };
        const auto res = r.go(arm, pool(2), o);
        const bool own = why == "own-reason";
        const std::string code = own ? "factory.uncertain" : why == "STOP" ? "factory.stop_file" : why == "PAUSE" ? "factory.pause_file" : "consent.stale";
        const int exitCode = own ? 3 : why == "STOP" ? 5 : 4;
        const std::string got = " (" + (res.ok() ? res.value().code + ", exit " + std::to_string(res.value().exitCode) : res.error().code) + ", sends " +
                                std::to_string(r.planted.sends.load()) + ")";
        check(res.ok() && res.value().code == code && res.value().exitCode == exitCode,
              "MG-4562 last song, " + why + ": the run ends with " + code + ", exit " + std::to_string(exitCode) + got);
        check(r.planted.sends == (own ? 2 : 1) && r.planted.refusedLate == (own ? 0 : 1), "MG-4562 last song, " + why + ": only what may go out goes out" + got);
        if (!own)
            check(readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["code"].asString() == kRunStoppingCode,
                  "MG-4562 last song, " + why + ": song 2 is refused by name");
    }
    {  // the consent withdrawn while song 1's program is being checked: it never starts, and the run pauses for a new approval
        Runner r;
        r.run = root / "consent-before-start";
        r.planted.subscription = true;
        r.planted.beforeStart = [&](int) { fs::remove(r.run / "consent.json"); };
        r.planted.answer = [](int) { return ok("SONG \"x\"\nEND OF SONG\n"); };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(2), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 1;
        int reads = 0;
        o.usage = [&]() -> std::optional<UsageReading> {
            ++reads;
            return UsageReading{10.0, 20.0, r.clock, "planted"};
        };
        const auto res = r.go(arm, pool(2), o);
        check(res.ok() && res.value().code == "consent.stale" && res.value().exitCode == 4 && r.planted.sends == 0 && r.planted.refusedLate == 1 && reads == 1,
              "MG-4562: consent withdrawn right before the start: 0 sends, no reading after it (" + (res.ok() ? res.value().code : std::string("error")) +
                  ", sends " + std::to_string(r.planted.sends.load()) + ", readings " + std::to_string(reads) + ")");
        check(readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["code"].asString() == kRunStoppingCode, "MG-4562: song 1 is refused by name");
    }
    {  // FR-005 with --wait-for-reset: the unsaved song's own weekly limit keeps its code; the run stops and never waits
        Runner r;
        r.run = root / "unsaved-weekly-wait";
        r.planted.subscription = true;
        std::atomic<std::int64_t> t{1800000000};
        std::atomic<bool> sent{false};
        r.planted.answer = [&](int) {
            sent = true;
            SendOutcome o = failed(FailureKind::SpendLimit, "cli.weekly_limit", "planted weekly");
            o.streamUnsaved = true;
            return o;
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(3), plan);
        (void)writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256);
        RunOptions o;
        o.jobs = 1;
        o.waitForReset = true;
        o.resetTickMs = 1;
        o.clock = [&t] { return ++t; };
        o.usage = [&]() -> std::optional<UsageReading> { return UsageReading{10.0, sent ? 100.0 : 20.0, ++t, "planted"}; };
        const auto res = r.go(arm, pool(3), o);
        check(res.ok() && res.value().code == "factory.weekly_limit" && res.value().exitCode == 5 && r.planted.sends == 1 &&
                  readFile(r.run / "events.log").find("\treset_wait\t") == std::string::npos,
              "MG-4562 FR-005: unsaved and at the weekly limit with --wait-for-reset: factory.weekly_limit, no wait (" +
                  (res.ok() ? res.value().code : std::string("error")) + ")");
    }
    {  // MG-4574 FR-004: a route that finds the command line changed since the plan refuses before the start; the run pauses
        Runner a;
        a.run = root / "argv-mismatch";
        a.planted.answer = [&](int) {
            return failed(FailureKind::PolicyRefused, "factory.argv_mismatch",
                          "the command line differs from the approved plan (planned aaaa, now bbbb); read the plan and approve it again with "
                          "`factory consent --run DIR --plan-sha256 SHA`; nothing was sent");
        };
        RunOptions one;
        one.jobs = 1;
        const auto ar = a.go(mockArm(root), pool(3), one);
        check(ar.ok() && ar.value().code == "factory.argv_mismatch" && ar.value().state == "paused" && ar.value().exitCode == 4 && a.planted.sends == 1 &&
                  ar.value().message.rfind("cell 1: the command line differs from the approved plan", 0) == 0,
              "MG-4574: factory.argv_mismatch pauses the run (exit 4) and no further song is sent (" + (ar.ok() ? ar.value().code : std::string("error")) + ")");
        const Json pin = readJson(a.run / "run.json");
        check(!pin["cells"].asArray().front().contains("argv_sha256"), "MG-4574 FR-006: a mock arm pins no command line (its plan hash as before)");
    }
    {  // MG-4574 plan version (lead decision under decision 449): a pool from before keeps its plan hash; a version-2 plan's hash
       // covers the command line; a planned folder keeps its version
        const auto row = [](const char* argv) {
            return Json(JsonObject{{"number", Json(1)}, {"request_sha256", Json("r")}, {"argv_sha256", Json(argv)}});
        };
        const auto pinOf = [&](const char* argv, bool v2) {
            Json p(JsonObject{{"schema", Json(kRunSchema)}, {"cells", Json(JsonArray{row(argv)})}});
            if (v2) p["plan_version"] = Json(kPlanVersionArgv);
            return p;
        };
        const Json before(JsonObject{{"schema", Json(kRunSchema)},
                                     {"cells", Json(JsonArray{Json(JsonObject{{"number", Json(1)}, {"request_sha256", Json("r")}})})}});
        check(planSha256(pinOf("aaaa", false)) == sha256Hex(before.dump()) && planSha256(pinOf("aaaa", false)) == planSha256(pinOf("bbbb", false)),
              "MG-4574: a plan without a version hashes exactly as before MG-4574 (its command line is checked at the send)");
        check(planSha256(pinOf("aaaa", true)) != planSha256(pinOf("bbbb", true)) && planSha256(pinOf("aaaa", true)) == sha256Hex(pinOf("aaaa", true).dump()),
              "MG-4574: a version-2 plan's hash covers the command line");
        const Json kept = pinOf("aaaa", false);
        (void)planSha256(kept);
        check(kept["cells"].asArray().front().contains("argv_sha256"), "MG-4574: the hash leaves the plan itself untouched");
        Arm cli = parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")},
                                           {"cli_version", Json("2.0")}}),
                           root).value();
        const fs::path v2 = root / "plan-v2", v1 = root / "plan-v1";
        auto p2 = planRun(cli, pool(2), "pool-sha", v2, 0, "dev", kCellsSchema, "", "", Json(), Json(), false, false, "", kPlanVersionArgv);
        auto p1 = planRun(cli, pool(2), "pool-sha", v1, 0, "dev", kCellsSchema, "", "", Json(), Json(), false, false, "", 1);
        check(p2.ok() && p2.value()["plan_version"].asInt() == kPlanVersionArgv && p1.ok() && !p1.value().contains("plan_version") &&
                  p1.value()["cells"].asArray().front()["argv_sha256"].asString().size() == 64,
              "MG-4574: a version-2 pool gives a version-2 plan; a pool from before gives a plan without a version that still pins argv_sha256");
        auto again2 = planRun(cli, pool(2), "pool-sha", v2, 0, "dev", kCellsSchema, "", "", Json(), Json(), false, false, "", 1);
        auto again1 = planRun(cli, pool(2), "pool-sha", v1, 0, "dev", kCellsSchema, "", "", Json(), Json(), false, false, "", kPlanVersionArgv);
        check(again2.ok() && again2.value()["plan_version"].asInt() == kPlanVersionArgv && again1.ok() && !again1.value().contains("plan_version") &&
                  planSha256(again1.value()) == planSha256(p1.value()),
              "MG-4574: a planned folder keeps its plan version and its hash, whatever the caller gives later");
        check(!parsePool(Json(JsonObject{{"schema", Json(kCellsSchema)}, {"plan_version", Json(3)},
                                         {"cells", Json(JsonArray{Json(JsonObject{{"number", Json(1)}, {"title", Json("T")}, {"brief", Json("b")}, {"seed", Json(1)}})})}}))
                   .ok(),
              "MG-4574: a pool naming another plan version is refused");
    }
    {  // MG-4562 FR-005, FR-006: codes after the early stop (one job: the records of MG-3930, one more events.log line)
        auto refusedUnsaved = [](FailureKind k, const std::string& code) {
            SendOutcome o = failed(k, code, "planted " + code);
            o.streamUnsaved = true;
            return o;
        };
        RunOptions one;
        one.jobs = 1;
        Runner w;
        w.run = root / "unsaved-weekly-own";
        w.planted.answer = [&](int) { return refusedUnsaved(FailureKind::SpendLimit, "cli.weekly_limit"); };
        const auto wr = w.go(mockArm(root), pool(3), one);
        check(wr.ok() && wr.value().code == "factory.weekly_limit" && wr.value().exitCode == 5 && w.planted.sends == 1,
              "MG-4562 FR-005: the same cell unsaved and refused for the weekly limit ends with factory.weekly_limit (" +
                  (wr.ok() ? wr.value().code : std::string("error")) + ")");
        Runner l;
        l.run = root / "unsaved-login-own";
        l.planted.answer = [&](int) { return refusedUnsaved(FailureKind::Authentication, "cli.login"); };
        const auto lr = l.go(mockArm(root), pool(3), one);
        check(lr.ok() && lr.value().code == "factory.login" && l.planted.sends == 1, "MG-4562 FR-005: a login refusal of the same cell keeps factory.login");
        Runner cr;
        cr.run = root / "unsaved-credit-own";
        cr.planted.answer = [&](int) { return refusedUnsaved(FailureKind::SpendLimit, "cli.credit_limit"); };
        const auto crr = cr.go(mockArm(root), pool(3), one);
        check(crr.ok() && crr.value().code == "factory.credit_limit" && cr.planted.sends == 1,
              "MG-4562 FR-005: a credit refusal of the same cell keeps factory.credit_limit (" + (crr.ok() ? crr.value().code : std::string("error")) + ")");
        Runner se;
        se.run = root / "unsaved-session-own";
        se.planted.answer = [&](int) { return refusedUnsaved(FailureKind::RateLimited, "cli.session_limit"); };
        const auto sr = se.go(mockArm(root), pool(3), one);
        check(sr.ok() && sr.value().code == "factory.reply_unsaved" && sr.value().exitCode == 5 && se.planted.sends == 1,
              "MG-4562 FR-005: a session limit of the same cell leaves factory.reply_unsaved (" + (sr.ok() ? sr.value().code : std::string("error")) + ")");
        Runner ml;
        ml.run = root / "unsaved-model-own";
        ml.planted.answer = [&](int) { return refusedUnsaved(FailureKind::SpendLimit, "cli.model_limit"); };
        const auto mr = ml.go(mockArm(root), pool(3), one);
        check(mr.ok() && mr.value().code == "factory.reply_unsaved" && ml.planted.sends == 1, "MG-4562 FR-005: a model limit of the same cell leaves factory.reply_unsaved");
        // a weekly stop set by cell 2 before cell 1's store fails is kept
        Runner o2;
        o2.run = root / "unsaved-weekly-other";
        o2.planted.gather = 2;
        o2.planted.answer = [&](int n) {
            if (n == 2) return failed(FailureKind::SpendLimit, "cli.weekly_limit", "planted weekly");
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (readFile(o2.run / "events.log").find("\tend\t2\t1\t") == std::string::npos && std::chrono::steady_clock::now() < until)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
            o.streamUnsaved = true;
            return o;
        };
        RunOptions two;
        two.jobs = 2;
        const auto orr = o2.go(mockArm(root), pool(4), two);
        check(orr.ok() && orr.value().code == "factory.weekly_limit" && o2.planted.sends == 2 && !fs::exists(o2.run / "cells" / "003" / "attempt-1"),
              "MG-4562 FR-005: a weekly stop of another job set before is kept (" + (orr.ok() ? orr.value().code : std::string("error")) + ")");
        // FR-006: one job, the stream unsaved: the record of MG-3930 and one reply_unsaved line before the end line
        const std::string ev = readFile(w.run / "events.log");
        check(ev.find("\treply_unsaved\t1\t1\tstopped\tstream.jsonl") != std::string::npos &&
                  ev.find("\treply_unsaved\t1\t1\t") < ev.find("\tend\t1\t1\t"),
              "MG-4562 FR-006: one job: one reply_unsaved line before the cell's end line");
    }

    // --- MG-3912: an answer that Claude Code continued by itself
    {
        auto line = [](const char* id, const std::string& text, const char* stop = "null") {
            return std::string(R"({"type":"assistant","message":{"id":")") + id + R"(","content":[)" +
                   (text.empty() ? std::string(R"({"type":"thinking","thinking":""})") : Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump()) +
                   R"(],"stop_reason":)" + stop + R"(,"usage":{"output_tokens":8}}})" + "\n";
        };
        const std::string synthetic = R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n";
        auto result = [](int turns, int tokens) {
            return R"({"type":"result","num_turns":)" + std::to_string(turns) + R"(,"usage":{"output_tokens":)" + std::to_string(tokens) + "}}\n";
        };
        SendOutcome normal = ok("SONG");
        normal.response.stopReason = StopReason::EndTurn;
        const StructuredResponse& r = normal.response;
        auto signs = [&](const std::string& stream) {
            std::string all;
            for (const auto& s : continuationSigns(streamFacts(stream), r, 128000)) all += (all.empty() ? "" : " ") + s;
            return all;
        };
        check(signs(line("a", "") + line("a", "SONG") + result(1, 128000)).empty(), "one reply in two lines, at the limit exactly: normal");
        check(signs("").empty() && signs(R"({"type":"user","message":{}})" "\n" + line("a", "SONG") + result(1, 9)).empty(), "no stream, or a plain user line: normal");
        check(signs(line("a", "") + synthetic) == "synthetic_message", "the synthetic message alone");
        check(signs(line("a", "SONG") + result(2, 9)) == "num_turns", "two turns alone");
        check(signs(line("a", "SONG") + result(1, 128001)) == "output_tokens", "more output tokens than the arm allows");
        check(signs(line("a", "SONG") + line("b", "END") + result(1, 9)) == "message_ids", "two message ids alone");
        check(signs(line("a", "SONG", "\"max_tokens\"") + result(1, 9)) == "reply_stop_reason", "a reply cut off below a normal last stop reason");
        const std::string real = line("a", "") + synthetic + line("b", "") + line("b", "SONG") + result(2, 251204);
        check(signs(real) == "synthetic_message num_turns output_tokens message_ids", "the shape of the real record");
        // Claude Code's own error message is no reply and no turn; its words are kept as the reason only.
        const std::string own = R"({"type":"assistant","message":{"id":"z","model":"<synthetic>","content":[{"type":"text","text":"API Error: planted"}]}})" "\n";
        const std::string failedEnd = R"({"type":"result","is_error":true,"num_turns":4,"result":"API Error: the answer exceeded the 9 output token maximum","usage":{"output_tokens":36}})" "\n";
        const std::string four = line("a", "") + synthetic + line("b", "") + synthetic + line("c", "") + synthetic + line("d", "PART");
        const StreamFacts limit = streamFacts(four + own + failedEnd);
        check(limit.replies.size() == 4 && limit.replies.back().text == "PART" && limit.outputLimitError && limit.errorText.find("exceeded") != std::string::npos,
              "four replies and Claude Code's own error message: 4 replies, not 5");
        check(assistantTurnTexts(four + own + failedEnd) == std::vector<std::string>{"PART"}, "its error message is no turn");
        check(streamFacts(line("a", "SONG") + result(1, 9)).errorText.empty(), "a normal answer has no error words");
        // The planted fault: the last stop reason alone calls this answer finished; the facts of the stream hold it.
        check(classify(r, 1).state == "replied" && classify(r, 1, true).state == "held" && classify(r, 1, true).cls == "continued",
              "the last stop reason alone would call it finished");
        StructuredResponse spend;
        spend.failure = makeFailure(FailureKind::SpendLimit, "cli.usage_limit", "limit");
        check(classify(spend, 1, true).cls == "spend", "a usage limit keeps its class and stops the run");

        Runner run;
        run.run = root / "continued";
        run.planted.answer = [&](int) {
            SendOutcome o = normal;
            o.rawStream = real;
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        (void)run.go(arm, pool(2), o);
        const Json rec = readJson(run.run / "cells" / "001" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "held" && rec["code"].asString() == "factory.cli_continued" && rec["stop_reason"].asString() == "end_turn" &&
                  rec["continuation"]["output_tokens"].asInt() == 251204 && rec["continuation"]["replies"].asArray().size() == 2 &&
                  rec["continuation"]["replies"].asArray()[0]["stop_reason"].isNull() && rec["continuation"]["replies"].asArray()[0]["cut_off"].asBool(),
              "a run holds it, with its facts");
        run.planted.sends = 0;
        (void)run.go(arm, pool(2), o);
        check(run.planted.sends == 0, "a continued cell is not sent again");
        // Claude Code can reach its own error end before the factory ends it; an arm without the setting gets the same answer.
        for (const bool allowed : {false, true}) {
            Runner late;
            late.run = root / (allowed ? "late-allowed" : "late");
            late.planted.answer = [&](int) {
                SendOutcome e = failed(FailureKind::ServerError, "cli.error_result", "the CLI reported an error result");
                e.rawStream = four + own + failedEnd;
                return e;
            };
            Arm set = arm;
            set.allowContinuation = allowed;
            (void)late.go(set, pool(1), o);
            const Json end = readJson(late.run / "cells" / "001" / "attempt-1" / "record.json");
            check(end["code"].asString() == (allowed ? "factory.reply_limit_reached" : "factory.cli_continued") &&
                      end["state"].asString() == (allowed ? "failed" : "held") && end["limit_reached"]["replies"].asInt() == 4 &&
                      !end["continuation"]["ended_by_factory"].asBool(true),
                  "the error end of a continued answer: " + end["code"].asString());
        }

        auto joined = [](const std::string& a, const std::string& b) {
            std::vector<StreamReply> v(2);
            v[0].text = a;
            v[1].text = b;
            return joinContinued(v);
        };
        const Join whole = joined("", "SONG \"a\"\nEND OF SONG");
        check(whole.resolved && !whole.joined && whole.text == "SONG \"a\"\nEND OF SONG", "only thinking first: the second text is the song");
        check(joined("SONG \"a\"\nTEMPO 100\n", "SECTION A\nEND OF SONG").resolved, "a split at a line end is joined");
        check(joined("SONG \"a\"\nTEMPO 100\nG A1 B1 C", "TEMPO 100\nG A1 B1 C2 D2\nEND OF SONG").text == "SONG \"a\"\nTEMPO 100\nG A1 B1 C2 D2\nEND OF SONG",
              "a repeated end is joined once");
        const std::string sheet = "CHART 3\nSONG \"a\"\n";  // a song sheet may ask for the CHART line first
        const Join restart = joined(sheet + "TEMPO 10", sheet + "TEMPO 100\nEND OF SONG\n");
        check(restart.resolved && restart.rule == "last_alone" && restart.text == sheet + "TEMPO 100\nEND OF SONG\n", "a song that starts again with its CHART line is used alone");
        check(!joined("SONG \"a\"\nG A1 B1 C", "#4 D2\nEND OF SONG").resolved, "a split inside a line is a guess");
        check(!joined("SONG \"a\"\nTEMPO 100\n", "Here is the rest of it.\nSECTION A").resolved, "words outside the chart are not joined");
        // The BAR lines of a joined song (synthetic charts).
        const std::string head = "SONG \"a\"\nPAT p KIT\nBARS 4\nBAR 1\nkick X...\nBAR 2\nkick X...\n";
        const std::string end = "SECTION A\nEND OF SONG\n";
        const Join bars = joined(head, "BAR 3\nkick X...\nBAR 4\nkick X...\n" + end);
        check(bars.resolved && bars.joined && bars.barRule && bars.text == head + "BAR 3\nkick X...\nBAR 4\nkick X...\n" + end && bars.seams.size() == 1 && bars.seams[0].line == 8,
              "a clean split between bars is joined exactly, with the seam's line");
        check(joined(head, "snare X...\nBAR 3\nkick X...\nBAR 4\n" + end).resolved, "a split inside a bar, at a line end, is joined");
        check(!joined(head, "BAR 2\nsnare X...\nBAR 3\nBAR 4\n" + end).resolved, "a bar repeated at the seam with other lines is held");
        const Join again2 = joined(head, "BAR 2\nkick X...\nBAR 3\nBAR 4\n" + end);
        check(again2.resolved && again2.text == head + "BAR 3\nBAR 4\n" + end && again2.seams[0].kind == "repeat" && again2.seams[0].line == 6 &&
                  again2.seams[0].removed == "BAR 2\nkick X...",
              "the last bar, written again with the same lines, is there once; the seam keeps the first copy");
        const std::string tail = "BAR 2\nkick X...\nsnare ....X...\nBAR 3\nBAR 4\n" + end;
        const Join longer = joined(head, tail), halfLine = joined(head + "sna", tail), only = joined("SONG \"a\"\nPAT p KIT\nBARS 2\nBAR 1\n", "BAR 1\nkick X...\nBAR 2\n" + end);
        check(longer.resolved && longer.text == head.substr(0, head.find("BAR 2")) + tail, "a first copy that is the beginning of the second: the second stays");
        check(halfLine.resolved && halfLine.text == longer.text, "also when the first copy ends inside a line");
        check(only.resolved && only.text == "SONG \"a\"\nPAT p KIT\nBARS 2\nBAR 1\nkick X...\nBAR 2\n" + end, "a BAR line alone, written again, is there once");
        const Join louder = joined("SONG \"a\"\nPAT p LEAD\nBAR 3\nM @90 [E4 G4 C5] 16\n", "BAR 3\nM @80 [E4 G4 C5] 16\nBAR 4\n" + end);
        check(!louder.resolved && louder.unresolvedNote.find("BAR 3 comes again with other lines") != std::string::npos, "one loudness changed: held");
        check(!joined(head, "BAR 1\nkick X...\nBAR 2\nkick X...\nBAR 3\nBAR 4\n" + end).resolved, "two bars again are held");
        // M, G, S and A lines are bars one after the other (research counted 56 such pairs in whole songs)
        const std::string lead = "SONG \"a\"\nPAT p LEAD\n", chord = "M [E4 G4 C5] 16";
        for (const auto& [before, after] : {std::pair{lead + chord + "\n", chord + "\n" + end}, std::pair{lead + chord, chord + "\n" + end}}) {
            const Join second = joined(before, after), old = joinTurns({before, after});
            check(!second.resolved && second.unresolvedNote.find("it can be a second bar") != std::string::npos, "the same whole M line after the cut is held");
            check(!old.resolved && old.text.empty(), "also without the setting");
        }
        const Join brief = joined(lead + "G C4\nM D4\n", "G C4\nM D4\n" + end);
        check(!brief.resolved && brief.unresolvedNote.find("it can be a second bar") != std::string::npos, "two short whole lines that come again are held too");
        // MG-4199: Verse, Chorus, Verse, Chorus, cut between the pairs: nothing is written twice, no section may go
        const std::string pair = "SECTION \"Verse\" bars=4\n1-4 p\nSECTION \"Chorus\" bars=4\n1-4 p\n", song = "SONG \"a\"\nPAT p KIT\nkick X...\n" + pair;
        for (const std::string& before : {song, song.substr(0, song.size() - 1)}) {
            const Join form = joined(before, pair + "END OF SONG\n"), old = joinTurns({before, pair + "END OF SONG\n"});
            check(!form.resolved && form.unresolvedNote.find("the same section played a second time") != std::string::npos, "sections that come again are held");
            check(!old.resolved && old.text.empty(), "sections that come again: held also without the setting");
        }
        // MG-4199: the cut lies inside a section line after a whole one; and a section line under 12 characters is no repeat
        check(!joined(song + "SECTION \"Ver", pair + "SECTION \"Verse\" bars=4\n1-4 p\nEND OF SONG\n").resolved, "sections come again after an unfinished section line: held");
        const Join tiny = joined("SONG \"a\"\nPAT p KIT\nkick X...\nSECTION A\n", "SECTION A\n1-4 p\nEND OF SONG\n");
        check(tiny.resolved && tiny.text == "SONG \"a\"\nPAT p KIT\nkick X...\nSECTION A\nSECTION A\n1-4 p\nEND OF SONG\n", "a very short section line stands there twice; nothing is taken out");
        const Join inside = joined(lead + "M [E4 G4 C5]", chord + "\n" + chord + "\n" + end);
        check(inside.resolved && inside.text == lead + chord + "\n" + chord + "\n" + end && inside.seams[0].removed == "M [E4 G4 C5]", "an M line cut in the middle and written again is there once");
        const Join drum = joined(head + "snare ....X...\n", "snare ....X...\nBAR 3\nBAR 4\n" + end);
        check(drum.resolved && drum.text == head + "snare ....X...\nBAR 3\nBAR 4\n" + end && drum.seams[0].removed == "snare ....X...", "a whole drum line that comes again is there once");
        const Join inBar = joined(head + "snare ....X...", "snare ....X...X...\nBAR 3\nBAR 4\n" + end);
        check(inBar.resolved && inBar.seams[0].kind == "repeat" && inBar.text == head + "snare ....X...X...\nBAR 3\nBAR 4\n" + end,
              "a repeated line that is no BAR line is joined once");
        check(!joined(head, "BAR 1\nkick X...\nBAR 3\nBAR 4\n" + end).resolved, "a bar that goes back is held");
        const Join lost = joined(head, "kick X...\nBAR 4\nkick X...\n" + end);
        check(!lost.resolved && lost.unresolvedNote.find("BAR 4 of PAT p") != std::string::npos, "a lost BAR line at the seam is held and named");
        check(!joined(head, end).resolved, "lost last bars at the seam are held");
        const std::string full = head + "BAR 3\nBAR 4\n";
        check(joined(full, "PAT q = p\nBAR 3\nkick X.X.\n" + end).resolved, "a copied pattern may start at bar 3");
        check(joined(full + "PAT q = p\n", "BAR 3\nkick X.X.\n" + end).resolved, "also when the seam is before that bar");
        check(joined(full, "PAT q KIT\nBAR 3\nkick X.X.\n" + end).resolved, "a new pattern after the seam need not start at bar 1");
        const Join inLine = joined("SONG \"a\"\nG A1 B1 C", "#4 D2\nEND OF SONG");
        check(inLine.unresolvedNote.find("line 2: G A1 B1 C <<SEAM>> #4 D2") != std::string::npos, "the hold message shows the line with its seam");
        const std::string again = "# notes\nSONG \"a\"\nTEMPO 90\nEND OF SONG\n";
        const Join alone = joined("SONG \"a\"\nTEMPO 100\n", again);
        check(alone.resolved && !alone.joined && alone.rule == "last_alone" && alone.text == again && alone.setAside == std::vector<int>{1},
              "a whole song that starts again is used alone; the earlier text is set aside");
        const Join half = joined("SONG \"a\"\nTEMPO 100\n", "SONG \"a\"\nTEMPO 90\n");
        check(!half.resolved && half.rule == "undecided" && half.text.empty(), "a song that starts again and is not whole is held");
        check(whole.rule == "one_text" && joined("SONG \"a\"\n", "SECTION A\nEND OF SONG").rule == "joined", "the rule is named");
        check(!joined("SONG \"a\"\nEND OF SONG\n", "SECTION B\nEND OF SONG").resolved, "text after the end of the song is not joined");
        check(!joined("SONG \"a\"\n", "").resolved, "a last reply without text is not a finished song");

        Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("m")}, {"cli_version", Json("v")}});
        const std::string plain = parseArm(j, root).value().label;
        check(plain == "d633d42c32552fc542ca90239a865795bb7edacc5f7b1c6063eebc0033d53176", "an arm without the setting keeps its label");
        j["allow_continuation"] = Json(true);
        check(parseArm(j, root).ok() && parseArm(j, root).value().allowContinuation && parseArm(j, root).value().label != plain, "the setting is part of the label");
        j["allow_continuation"] = Json(false);
        check(!parseArm(j, root).ok(), "false is refused: leave it out");
        // --- MG-4251: the arm names the checks that hold a joined song
        j["allow_continuation"] = Json(true);
        const std::string allowed = parseArm(j, root).value().label;
        const auto names = [](std::initializer_list<const char*> list) {
            JsonArray a;
            for (const char* n : list) a.push_back(Json(n));
            return Json(a);
        };
        for (const auto& good : {names({"part_length"}), names({"drum_rows", "line_twice"}), names({"part_length", "unplaced_part", "drum_rows", "empty_bar", "line_twice"})}) {
            j["join_checks"] = good;
            const auto a = parseArm(j, root);
            check(a.ok() && a.value().joinChecks.size() == good.asArray().size() && a.value().label != allowed, "the checks are part of the label: " + good.dump());
        }
        for (const auto& bad : {names({}), names({"line_twice", "drum_rows"}), names({"drum_rows", "drum_rows"}), names({"complete"}), Json("part_length"), Json(true), Json()}) {
            j["join_checks"] = bad;
            const auto a = parseArm(j, root);
            check(!a.ok() && a.error().message.find("join_checks is a list") != std::string::npos, "refused with the rule: " + bad.dump());
        }
        j["join_checks"] = names({"part_length"});
        j.mutObject().erase("allow_continuation");
        check(!parseArm(j, root).ok() && parseArm(j, root).error().message.find("join_checks needs") != std::string::npos, "refused where no song is joined");
        Json m(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}, {"allow_continuation", Json(true)}});
        check(!parseArm(m, root).ok(), "only for the cli route");
    }

    // --- MG-4119: Claude's safety check (invented streams of the real shape; read through the real stream reader)
    {
        const Arm sarm = mockArm(root / "safety-arm");
        Arm allowed = sarm;
        allowed.allowContinuation = true;
        const std::string init = R"({"type":"system","subtype":"init","session_id":"s","model":"claude-opus-5-5","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none","claude_code_version":"0.0.0-fake"})" "\n";
        auto said = [](const std::string& id, const std::string& text) {
            return R"({"type":"assistant","message":{"id":")" + id + R"(","model":"claude-opus-5-5","content":[)" +
                   (text.empty() ? std::string(R"({"type":"thinking","thinking":""})") : Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump()) +
                   R"(],"stop_reason":null}})" "\n";
        };
        const std::string retry = R"({"type":"user","isSynthetic":true,"refusal_retry":true,"message":{"role":"user","content":[{"type":"text","text":"invented"}]}})" "\n";
        const std::string event = R"({"type":"system","subtype":"model_refusal_no_fallback","api_refusal_category":"invented_category"})" "\n";
        const std::string own = R"({"type":"assistant","message":{"id":"z","model":"<synthetic>","content":[{"type":"text","text":"API Error: invented"}],"stop_reason":"refusal"}})" "\n";
        const std::string stopEnd = R"({"type":"result","subtype":"success","is_error":true,"stop_reason":"refusal","terminal_reason":"api_error","safety_stops":2,"num_turns":2,"result":"API Error: invented","usage":{"output_tokens":9}})" "\n";
        const std::string song = "SONG \"x\"\nTEMPO 100\nSECTION A\nEND OF SONG\n";
        const std::string okEnd = R"({"type":"result","subtype":"success","is_error":false,"stop_reason":"end_turn","safety_stops":1,"num_turns":2,"result":)" + Json(song).dump() + R"(,"usage":{"output_tokens":9}})" "\n";
        const std::string stopped = init + said("a", "") + retry + said("b", "") + event + own + stopEnd;
        const std::string stoppedText = init + said("a", "SONG \"x\"\nTEMPO 90\n") + retry + said("b", "") + event + own + stopEnd;
        const std::string retried = init + said("a", "") + retry + said("b", song) + okEnd;
        const std::string retriedText = init + said("a", "SONG \"x\"\nTEMPO 90\n") + retry + said("b", song) + okEnd;
        CliExpectations e;
        e.model = "claude-opus-5-5";
        auto from = [&](const std::string& stream) {
            SendOutcome o;
            o.response = parseCliStream(stream, e, true).response;
            o.rawStream = stream;
            return o;
        };
        check(from(stopped).response.failure.code == "cli.safety_stop" && from(stoppedText).response.failure.code == "cli.safety_stop", "the reader names the stop");
        check(from(retried).response.ok && from(retriedText).response.ok, "an answer after the retry is ok for the reader");
        RunOptions o;
        o.jobs = 1;
        auto rec = [](const fs::path& run, int cell, int attempt = 1) {
            return readJson(run / "cells" / ("00" + std::to_string(cell)) / ("attempt-" + std::to_string(attempt)) / "record.json");
        };
        for (const Arm* a : std::vector<const Arm*>{&sarm, &allowed}) {  // with and without allow_continuation: the safety stop comes first
            Runner r;
            r.run = root / (a == &sarm ? "safety-run" : "safety-run-allowed");
            r.planted.answer = [&](int n) { return n == 2 ? from(stoppedText) : ok(song); };
            auto res = r.go(*a, pool(3), o);
            const Json two = rec(r.run, 2);
            const std::string tag = a == &sarm ? " (no continuation allowed)" : " (continuation allowed)";
            check(res.ok() && res.value().code.empty() && r.planted.sends == 3, "a safety stop does not halt the run; cells 1 and 3 are sent" + tag);
            check(two["state"].asString() == "held" && two["class"].asString() == "safety_stop" && two["code"].asString() == "cli.safety_stop" &&
                      two["next_action"].asString() == kSafetyStopNext, "the cell is held as a safety stop with the plain next step" + tag);
            check(two["safety_stop"]["category"].asString() == "invented_category" && two["safety_stop"]["safety_stops"].asInt() == 2 &&
                      two["safety_stop"]["retries"].asInt() == 1 && two["safety_stop"]["text_kept"].asBool() && two["safety_stop"]["incomplete"].asBool(),
                  "the record names the stop, the retries and the kept text" + tag);
            const fs::path dir = r.run / "cells" / "002" / "attempt-1";
            check(readFile(dir / "reply.txt") == "SONG \"x\"\nTEMPO 90\n" && !fs::exists(dir / "joined.txt") && !fs::exists(dir / "reply-1.txt") &&
                      !two.contains("continuation"), "the text before the stop is kept, never joined, no continuation" + tag);
            check(two["bench"]["state"].asString() == "refused" && two["bench"]["safety_stop"].asBool(), "the bench part counts it refused and marks it" + tag);
            r.planted.sends = 0;
            (void)r.go(*a, pool(3), o);
            check(r.planted.sends == 0, "factory run does not take it again" + tag);
            RunOptions again = o;
            again.rerunCell = 2;
            auto refused = r.go(*a, pool(3), again);
            check(!refused.ok() && refused.error().code == "factory.safety_stop_unchanged" && r.planted.sends == 0 &&
                      !fs::exists(r.run / "cells" / "002" / "attempt-2"), "a rerun is refused and sends nothing" + tag);
            again.acceptUncertain = again.payAgain = true;  // MG-4409: the yes to a second payment opens no safety stop
            auto stillRefused = r.go(*a, pool(3), again);
            check(!stillRefused.ok() && stillRefused.error().code == "factory.safety_stop_unchanged" && r.planted.sends == 0, "also with --pay-again" + tag);
            auto st = runStatus(r.run);
            check(st.ok() && st.value()["counts"]["refused"].asInt() == 1 && st.value()["counts"]["safety_stopped"].asInt() == 1 &&
                      st.value()["cells"].asArray()[1]["note"].asString() == "stopped by Claude's safety check", "status counts it refused and names it" + tag);
        }
        {  // two stops in a row are no repeated error
            Runner r;
            r.run = root / "safety-twice";
            r.planted.answer = [&](int n) { return n <= 2 ? from(stopped) : ok(song); };
            auto res = r.go(sarm, pool(3), o);
            check(res.ok() && res.value().code.empty() && r.planted.sends == 3 && res.value().errorKey.empty(), "two safety stops in a row do not stop the run");
            check(!fs::exists(r.run / "cells" / "001" / "attempt-1" / "reply.txt") && !rec(r.run, 1)["safety_stop"]["text_kept"].asBool(),
                  "thinking alone is no text");
        }
        {  // an old record under an older name, beside a stream that shows the stop: refused, named, never rewritten
            Runner r;
            r.run = root / "safety-old";
            r.planted.answer = [&](int n) {
                SendOutcome x = failed(FailureKind::ServerError, "cli.model_swap", "invented older reading");
                x.rawStream = n == 1 ? stopped
                                     : init + said("a", "x") + R"({"type":"assistant","message":{"id":"b","model":"claude-sonnet-5","content":[]}})" "\n" + stopEnd;
                return x;
            };
            (void)r.go(sarm, pool(2), o);
            check(rec(r.run, 1)["code"].asString() == "cli.safety_stop" && rec(r.run, 2)["code"].asString() == "cli.model_swap",
                  "the stream decides a stop under another code; a really other model stays a model swap");
            Json old = rec(r.run, 1);  // the record as builds before MG-4119 wrote it
            old["code"] = Json("cli.model_swap");
            old["class"] = Json("other");
            old["state"] = Json("failed");
            old["safety_stop"] = Json();
            writeFile(r.run / "cells" / "001" / "attempt-1" / "record.json", old.dump() + "\n");
            const std::string before = readFile(r.run / "cells" / "001" / "attempt-1" / "record.json");
            check(safetyStopOf(r.run, 1) == "cli.model_swap" && safetyStopOf(r.run, 2).empty(), "an older name is a safety stop by its stream; another model is not");
            auto st = runStatus(r.run);
            check(st.ok() && st.value()["cells"].asArray()[0]["note"].asString() == "cell 1: a safety stop recorded under an older name (cli.model_swap)" &&
                      !st.value()["cells"].asArray()[1].contains("note"), "status names the old record only");
            RunOptions again = o;
            again.rerunCell = 1;
            r.planted.sends = 0;
            auto refused = r.go(sarm, pool(2), again);
            check(!refused.ok() && refused.error().code == "factory.safety_stop_unchanged" && r.planted.sends == 0, "the old record is not sent again either");
            check(readFile(r.run / "cells" / "001" / "attempt-1" / "record.json") == before, "the old record is not rewritten");
        }
        {  // research's ruling (2026-12-22) on an answer after Claude Code's own second try
            Runner held;
            held.run = root / "retry-held";
            held.planted.answer = [&](int) { return from(retried); };
            (void)held.go(sarm, pool(1), o);
            const Json one = rec(held.run, 1);
            check(one["state"].asString() == "held" && one["class"].asString() == "safety_retried" && one["code"].asString() == "factory.safety_retried" &&
                      one["safety_stop"]["retries"].asInt() == 1 && one["safety_stop"]["safety_stops"].asInt() == 1 && !one["safety_stop"]["text_before_stop"].asBool() &&
                      one["bench"]["state"].asString() == "stopped", "no continuation allowed: held (case 1)");
            Runner marked;
            marked.run = root / "retry-marked";
            marked.planted.answer = [&](int) { return from(retried); };
            (void)marked.go(allowed, pool(1), o);
            const Json two = rec(marked.run, 1);
            check(two["state"].asString() == "replied" && two["class"].asString() == "ok" && two["safety_stop"]["retries"].asInt() == 1 &&
                      two["bench"]["state"].asString() == "done" && two["bench"]["safety_stop"].asBool() &&
                      readFile(marked.run / "cells" / "001" / "attempt-1" / "reply.txt") == song, "continuation allowed, no text before: an answer with a mark (case 2)");
            check(runStatus(marked.run).value()["counts"]["safety_stopped"].asInt() == 1, "it counts as stopped once");
            Runner text;
            text.run = root / "retry-text";
            text.planted.answer = [&](int) { return from(retriedText); };
            (void)text.go(allowed, pool(1), o);
            const Json three = rec(text.run, 1);
            check(three["state"].asString() == "held" && three["class"].asString() == "safety_retried" && three["safety_stop"]["text_before_stop"].asBool() &&
                      three["next_action"].asString().find("may repeat or skip") != std::string::npos, "text before the stop: held until a person looked (case 3)");
            const std::string sha = three["reply_sha256"].asString();
            const fs::path dir = text.run / "cells" / "001" / "attempt-1";
            check(!acceptRetry(text.run, 1, "0000", "Person", 1).ok() && !fs::exists(dir / "acceptance.json"), "a wrong sha256 is refused and writes nothing");
            check(acceptRetry(marked.run, 1, sha, "Person", 1).error().code == "factory.accept_retry", "a cell without such an answer is refused");
            check(acceptRetry(text.run, 1, sha, "Person", 1).ok(), "a person accepts it");
            const Json accepted = withAcceptedJoin(dir, three);
            check(accepted["state"].asString() == "replied" && accepted["safety_stop"]["accepted_by"].asString() == "Person" && readJson(dir / "record.json") == three,
                  "accepted, the record unchanged");
            check(!acceptRetry(text.run, 1, sha, "Person", 1).ok(), "accepted once only");
            RunOptions again = o;
            again.rerunCell = 1;
            text.planted.sends = 0;
            auto refused = text.go(allowed, pool(1), again);
            check(!refused.ok() && refused.error().code == "factory.safety_stop_unchanged" && text.planted.sends == 0, "a stopped request is not sent again after a retry either");
        }
    }

    // --- the real shapes of 2026-12-22 (invented words): a weekly limit (MG-4047 FR-018), a second try at the output
    // maximum (w471, MG-4119 FR-018), a continuation, then the retry, then text (w873)
    {
        const Arm warm = mockArm(root / "real-arm");
        Arm more = warm;
        more.allowContinuation = true;
        CliExpectations e;
        e.model = "claude-opus-5-5";
        const std::string init = R"({"type":"system","subtype":"init","session_id":"s","model":"claude-opus-5-5","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none"})" "\n";
        auto said = [](const std::string& id, const std::string& text) {
            return R"({"type":"assistant","message":{"id":")" + id + R"(","model":"claude-opus-5-5","content":[)" +
                   (text.empty() ? std::string(R"({"type":"thinking","thinking":""})") : Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump()) + "]}}\n";
        };
        const std::string cont = R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n";
        const std::string retry = R"({"type":"user","isSynthetic":true,"refusal_retry":true,"message":{"role":"user","content":[]}})" "\n";
        const std::string song = "SONG \"x\"\nTEMPO 100\nSECTION A\nEND OF SONG\n";
        auto errorEnd = [](const std::string& words, int status) {
            const std::string w = Json(words).dump(), s = std::to_string(status);
            return R"({"type":"assistant","api_error_status":)" + s + R"(,"message":{"id":"e","model":"<synthetic>","stop_reason":"stop_sequence","content":[{"type":"text","text":)" + w +
                   R"(}]}})" "\n" R"({"type":"result","subtype":"success","is_error":true,"api_error_status":)" + s + R"(,"terminal_reason":"api_error","num_turns":3,"result":)" + w + "}\n";
        };
        const std::string weekly = init + said("a", "SONG \"x\"\nTEMPO 96\n") + cont +
                                   R"({"type":"rate_limit_event","rate_limit_info":{"status":"rejected","resetsAt":1798146000,"rateLimitType":"seven_day","utilization":1,"isUsingOverage":false}})" "\n" +
                                   errorEnd("You've hit your weekly limit \xC2\xB7 resets Dec 24, 4pm (America/New_York)", 429);
        auto from = [&](const std::string& stream) {
            SendOutcome o;
            const CliStreamRecord rec = parseCliStream(stream, e, true);
            o.response = rec.response;
            o.rawStream = stream;
            if (!rec.limit.kind.empty()) o.limit = cliLimitJson(rec.limit);
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        Runner wk;
        wk.run = root / "real-weekly";
        wk.planted.answer = [&](int) { return from(weekly); };
        auto res = wk.go(more, pool(2), o);
        const Json w = readJson(wk.run / "cells" / "001" / "attempt-1" / "record.json");
        check(w["code"].asString() == "cli.weekly_limit" && w["limit"]["resets_at"].asInt() == 1798146000 && w["state"].asString() == "refused",
              "the weekly limit is named with the reset time of the event: " + w["code"].asString());
        check(w["limit_text"]["incomplete"].asBool() && readFile(wk.run / "cells" / "001" / "attempt-1" / "reply-1.txt") == "SONG \"x\"\nTEMPO 96\n" &&
                  !fs::exists(wk.run / "cells" / "001" / "attempt-1" / "reply.txt") && w["next_action"].asString().find("reply-1.txt. It is incomplete.") != std::string::npos,
              "the text before the limit is kept and named incomplete");
        check(res.ok() && res.value().code == "factory.weekly_limit" && res.value().message.find("2026-12-24 16:00 EST") != std::string::npos &&
                  wk.planted.sends == 1, "the run stops with the reset time named and sends nothing more: " + (res.ok() ? res.value().message : std::string()));
        wk.planted.sends = 0;
        (void)wk.go(more, pool(2), o);
        check(wk.planted.sends == 1 && !fs::exists(wk.run / "cells" / "001" / "attempt-2"), "the refused cell is not sent again by itself");

        const std::string atMax = init + said("a", "") + retry + said("b", "") + cont + said("c", "SONG \"x\"\nTEMPO 90\n") +
                                  errorEnd("API Error: Claude's response exceeded the 128000 output token maximum.", 0);
        for (const Arm* a : std::vector<const Arm*>{&warm, &more}) {
            Runner mx;
            mx.run = root / (a == &warm ? "real-max" : "real-max-more");
            mx.planted.answer = [&](int) { return from(atMax); };
            (void)mx.go(*a, pool(1), o);
            const Json m = readJson(mx.run / "cells" / "001" / "attempt-1" / "record.json");
            check(m["state"].asString() == "held" && m["class"].asString() == "safety_retry_limit_reached" && m["code"].asString() == "factory.safety_retry_limit_reached" &&
                      m["next_action"].asString().find("safety check") != std::string::npos && m["next_action"].asString().find("output limit") != std::string::npos &&
                      m["safety_stop"]["incomplete"].asBool() && m["limit_reached"].isObject(),
                  "a second try at the output maximum is held, with both reasons: " + m["class"].asString());
            RunOptions again = o;
            again.rerunCell = 1;
            mx.planted.sends = 0;
            auto refused = mx.go(*a, pool(1), again);
            check(!refused.ok() && refused.error().code == "factory.safety_stop_unchanged" && mx.planted.sends == 0, "and not sent again");
        }

        const std::string w873 = init + said("a", "") + cont + said("b", "") + retry + said("c", song) +
                                 R"({"type":"result","subtype":"success","is_error":false,"stop_reason":"end_turn","safety_stops":1,"num_turns":3,"result":)" + Json(song).dump() + "}\n";
        Runner h;
        h.run = root / "real-873";
        h.planted.answer = [&](int) { return from(w873); };
        (void)h.go(warm, pool(1), o);
        Runner m;
        m.run = root / "real-873-more";
        m.planted.answer = [&](int) { return from(w873); };
        (void)m.go(more, pool(1), o);
        const Json held = readJson(h.run / "cells" / "001" / "attempt-1" / "record.json"), marked = readJson(m.run / "cells" / "001" / "attempt-1" / "record.json");
        check(held["class"].asString() == "safety_retried" && held["state"].asString() == "held", "continued, retried, no continuation allowed: held");
        check(marked["state"].asString() == "replied" && marked["safety_stop"]["retries"].asInt() == 1 && marked["continued"].asBool() &&
                  readFile(m.run / "cells" / "001" / "attempt-1" / "reply.txt") == song, "continued, retried, allowed, no text before: an answer with a mark");
    }

    // --- MG-3912 FR-029/030: a whole drum line at the seam, and the joined text read as a chart (invented funk charts)
    {
        const std::string head = "SONG \"Seam\"\nTEMPO 100\nMETRE 4/4\n\nPAT kitA KIT\nkick  X... .... ..x. .... | ..x. .... X.o. ....\n";
        const std::string pedal = "pedal .... x... .... x... | .... x... .... x...";
        const std::string tail = "open  .... .... .... ..x. | .... .... .... ..x.\n\nSECTION \"A\" bars=4\n1-4 kitA\n\nEND OF SONG\n";
        Join whole = joinTurns({head + pedal, tail});  // planted: without the break rule this is a join inside the line
        check(whole.resolved && whole.seams.size() == 1 && whole.seams[0].kind == "line_end" &&
                  whole.seams[0].note.find("missing line break was added after a whole drum line") != std::string::npos &&
                  whole.text == head + pedal + "\n" + tail && whole.seamLines == std::vector<int>{8},
              "a whole drum line, then the next lane: the break is added and named");
        check(joinedChartProblem(whole, "funk").empty(), "and it reads as a funk chart: " + joinedChartProblem(whole, "funk"));
        Join inGrid = joinTurns({head + "pedal .... x... .... x... | .... x... ..", ".. x...\n" + tail});
        check(inGrid.resolved && inGrid.seams[0].kind == "cut_line" && inGrid.text == head + pedal + "\n" + tail, "the same pair cut inside a grid is joined inside the line");
        check(joinedChartProblem(inGrid, "funk").empty(), "and reads as a chart");
        Join first = joinTurns({"SONG \"Seam\"\nTEMPO 100\n\nPAT kitA KIT\nkick  X... .... ..x. ....", "open  .... .... .... ..x.\n\nSECTION \"A\" bars=1\n1 kitA\n\nEND OF SONG\n"});
        const std::string atSeam = joinedChartProblem(first, "funk");  // no lane line before it to measure: joined inside the line
        check(first.resolved && first.seams[0].kind == "cut_line" && atSeam.find("line 5: drum grids use only") != std::string::npos &&
                  atSeam.find("(at a seam") != std::string::npos,
              "a join the reader cannot read is named at the seam: " + atSeam);
        Join own = joinTurns({head + pedal, tail + ""});
        own.text = std::string(own.text).replace(own.text.find("kick  X..."), 10, "kick  Z...");
        const std::string away = joinedChartProblem(own, "funk");
        check(away.find("line 6: drum grids use only") != std::string::npos && away.find("away from every seam") != std::string::npos,
              "a fault of the model's own text, away from the seam, is named so: " + away);
        check(joinedChartProblem(own, "unknown").empty() && !joinedChartProblem(own, "mixed").empty(), "an unknown dialect is not read; mixed reads both");

        // through the runner: held with the reader's line, every turn kept, nothing sent again
        RunOptions o;
        o.jobs = 1;
        o.dialect = "funk";
        Runner bad;
        bad.run = root / "seam-chart";
        bad.planted.answer = [&](int) {
            SendOutcome s = ok("");
            s.turns = {"SONG \"Seam\"\nTEMPO 100\n\nPAT kitA KIT\nkick  X... .... ..x. ....", "open  .... .... .... ..x.\n\nSECTION \"A\" bars=1\n1 kitA\n\nEND OF SONG\n"};
            s.response.text = s.turns[0] + s.turns[1];
            return s;
        };
        (void)bad.go(mockArm(root / "seam-arm"), pool(1), o);
        const Json held = readJson(bad.run / "cells" / "001" / "attempt-1" / "record.json");
        check(held["state"].asString() == "held" && held["code"].asString() == "factory.seam_unresolved" && !held["joined"]["resolved"].asBool() &&
                  held["joined"]["note"].asString().find("line 5") != std::string::npos && fs::exists(bad.run / "cells" / "001" / "attempt-1" / "reply.txt") &&
                  !fs::exists(bad.run / "cells" / "001" / "attempt-1" / "joined.txt"),
              "an unreadable join is held with the reader's line and reason: " + held["code"].asString() + " " + held["joined"]["note"].asString());
        bad.planted.sends = 0;
        (void)bad.go(mockArm(root / "seam-arm"), pool(1), o);
        check(bad.planted.sends == 0, "and not sent again");

        // MG-4199 FR-005: a song that starts over, in a run without allow_continuation: the record names the reply that was set aside
        const std::string opening = "Here is the chart.\n\nSONG \"Seam\"\nTEMPO 100\n\n", again =
            opening + "PAT kitA KIT\nkick  X... .... ..x. ....\n\nSECTION \"A\" bars=1\n1 kitA\n\nEND OF SONG\n";
        Runner over;
        over.run = root / "restart";
        over.planted.answer = [&](int) {
            SendOutcome s = ok(again);
            s.turns = {opening + "PAT kitA", again};
            return s;
        };
        (void)over.go(mockArm(root / "seam-arm"), pool(1), o);
        const fs::path attempt = over.run / "cells" / "001" / "attempt-1";
        const Json taken = readJson(attempt / "record.json");
        check(taken["state"].asString() == "replied" && taken["restart"]["set_aside"].dump() == "[1]" && !taken.contains("joined") && taken["reply_sha256"].asString() == sha256Hex(again) &&
                  !fs::exists(attempt / "joined.txt"),
              "a restart without the setting is recorded with the reply set aside: " + taken.dump().substr(0, 600));
    }

    // --- MG-4182: a seam inside a line of a continued song; the two readings decide (made-up funk charts only)
    {
        const std::string base = R"(SONG "Seam Test"
TEMPO 100
METRE 4/4

# the groove, two bars # played four times
PAT kitA KIT
kick  X... .... ..x. .... | ..x. .... X.o. ....
pedal .... x... .... x... | .... x... .... x...
open  .... .... .... ..x. | .... .... .... ..x.

PAT bassA BASS
BARS 2
BAR 1
M @90 A1 4 C2 4 E2 8
BAR 2
M @84 D2 4 C2 4 A1 8

PAT kitB KIT
BARS 8
kick  X... .... ..x. .... | ..x. .... X.o. .... | X... .... ..x. .... | ..x. .... X.o. ....
pedal .... x... .... x... | .... x... .... x... | .... x... .... x... | .... x... .... x...
BAR 4
N 13:0.5:snare:86 15:0.5:snare:58

SECTION "A" bars=4
1-2 kitA, bassA
3-4 kitA, bassA

SECTION "B" bars=8
1-8 kitB

END OF SONG
)";
        auto swap = [](std::string t, const std::string& from, const std::string& to) { return t.replace(t.find(from), from.size(), to); };
        auto pieces = [](const std::string& t, const std::string& marker, std::size_t off, bool dropBreak) {
            const std::size_t at = t.find(marker) + off;
            std::vector<StreamReply> v(2);
            v[0].text = t.substr(0, at);
            v[1].text = t.substr(at + (dropBreak ? 1 : 0));
            return v;
        };
        const auto songMidi = chartMidi(base, "funk");
        check(songMidi && !songMidi->empty() && !chartMidi(base, "unknown") && chartMidi("Here it is:\n" + base + "```\nmore words", "funk") == songMidi,
              "chartMidi exports the chart part of a reply, as midi-export does");
        {  // a CHART line above SONG is part of the chart: without it a CHORDS line is an error (the damage check found it)
            std::string chords = base;
            chords.replace(chords.find("1-2 kitA, bassA"), 0, "CHORDS 1-4 A7\n");
            check(!chartMidi(chords, "funk") && chartMidi("CHART 2\n" + chords, "funk") && chartMidi("Here it is:\nCHART 2\n\n# two\n" + chords, "funk") &&
                      !chartMidi("CHART 2\nTEMPO 90\n" + chords, "funk"),
                  "chartMidi starts at a CHART line above SONG, with only blank and comment lines between them");
        }
        {  // MG-4221: so is a HITS louder line there: a joined song that lost it would play the softer hits again
            const std::string meet = "SONG \"Meet\"\nTEMPO 100\nMETRE 4/4\nSEED 1\nPAT hard SNARE\nsnare ....X... ....X...\nPAT ghost SNARE\n"
                                     "snare ....g... ....g...\nSECTION \"A\" bars=2\n1-2 hard, ghost\nEND OF SONG\n";
            const auto plain = chartMidi(meet, "funk"), louder = chartMidi("HITS louder\n" + meet, "funk");
            check(plain && louder && *plain != *louder && chartMidi("Here it is:\nHITS louder\n\n# the accents\n" + meet, "funk") == louder,
                  "chartMidi keeps a HITS louder line above SONG");
            const auto declared = chartMidi("CHART 2\n" + meet, "funk"), both = chartMidi("Here:\nCHART 2\nHITS louder\n" + meet, "funk");
            check(declared && both && *both != *declared && chartMidi("Here:\nHITS louder\nCHART 2\n" + meet, "funk") == both,
                  "and a CHART line beside it");
            check(chartMidi("Words about\nHITS softer\n" + meet, "funk") == plain, "any other line above SONG is no part of the chart, as before");
            std::vector<StreamReply> v(2);
            v[0].text = "CHART 2\n";
            v[1].text = "HITS louder\n" + meet;
            const Join seam = joinContinued(v, "funk");
            check(seam.resolved && seam.text == v[0].text + v[1].text && chartMidi(seam.text, "funk") == both, "a cut before the line is a line end: " + seam.unresolvedNote);
            v[0].text = "Some words.\n";
            const Join alone = joinContinued(v, "funk");
            check(alone.resolved && alone.rule == "last_alone" && alone.text == v[1].text, "a last reply that begins with the line begins the song: " + alone.unresolvedNote);
        }
        const std::string grid = "pedal .... x... .... x... | .... x... .... x... | ";
        const std::string four = swap(swap(base, "BARS 8\nkick", "BARS 4\nkick"), "bars=8\n1-8 kitB", "bars=4\n1-4 kitB");
        const std::string seven = swap(base, "BAR 4\nN 13", "BAR 7\nN 13");
        const std::string lanes = swap(base, "PAT kitA KIT\nkick", "PAT kitA KIT\n# lanes\nkick");
        const std::string header = swap(base, "\nPAT bassA BASS", "\n# two bars of bass\nPAT bassA BASS");
        struct Case {
            const char* what;
            std::vector<StreamReply> replies;
            const char* reading;  // "" = held
            std::string want;     // the joined text, or words of the held note
        };
        std::vector<Case> cases{
            {"only the reading as sent reads as a song", pieces(base, "C2 4 E2 8", 1, false), "as_sent", base},
            {"a lost line break", pieces(base, "BAR 1\nM @90", 5, true), "with_break", base},
            {"both readings give the same MIDI", pieces(base, "# played", 0, false), "as_sent", base},
            {"a comment would swallow a PAT header (the w486 shape)", pieces(header, "# two bars of bass\nPAT", 18, true), "with_break", header},
            {"a grid of 4 bars, then BAR 4: no gap", pieces(four, grid, 10, false), "as_sent", four},
            {"both export and the MIDI differs", pieces(lanes, "# lanes\nkick", 7, true), "", "the MIDI differs"},
            {"a number cut in two (research's ruling: held)", pieces(base, "@90 A1", 2, false), "", "digits stand on both sides of the cut"},
            {"neither reads as a song", [&] { auto v = pieces(base, "C2 4 E2 8", 1, false); v[1].text = "Z" + v[1].text.substr(1); return v; }(), "",
             "neither reading reads as a song"},
            {"a grid of 4 bars, then BAR 7 at the seam in a pattern of 8 bars", pieces(seven, grid, 10, false), "", "a bar may be missing at the seam"},
        };
        for (const auto& c : cases) {
            const Join j = joinContinued(c.replies, "funk");
            const std::string tag = std::string(c.what) + ": " + (j.resolved ? "taken" : j.unresolvedNote);
            if (std::string(c.reading).empty()) {  // planted: the first reading taken when both are clean and differ
                check(!j.resolved && j.text.empty() && j.unresolvedNote.find(c.want) != std::string::npos &&
                          j.unresolvedNote.find("the replies meet inside line") != std::string::npos,
                      "held: " + tag);
                continue;
            }
            const Seam* s = j.seams.empty() ? nullptr : &j.seams.back();
            check(j.resolved && j.rule == "one_reading" && j.text == c.want && s && s->kind == "inside_line" && s->reading == c.reading &&
                      s->note.rfind("joined inside a line: ", 0) == 0 && !s->reason.empty() && s->before.size() <= 60 && !s->after.empty() &&
                      c.replies[0].text.size() >= s->before.size() &&
                      c.replies[0].text.compare(c.replies[0].text.size() - s->before.size(), s->before.size(), s->before) == 0,
                  "taken " + std::string(c.reading) + ": " + tag);
        }
        for (const char* none : {"", "unknown"})  // MG-4210 FR-006, planted: the note without the reason (a silent hold)
            for (const auto& cut : {pieces(base, "C2 4 E2 8", 1, false), pieces(base, "@90 A1", 2, false)}) {
                const Join j = joinContinued(cut, none);
                check(!j.resolved && j.unresolvedNote.rfind("the replies meet inside line ", 0) == 0 &&
                          j.unresolvedNote.find("; no dialect was given to read the cut against (funk, industrial or mixed)") != std::string::npos,
                      "with no dialect the cut is held and the note says so: " + j.unresolvedNote);
            }
        {  // three pieces: a lost break, then a cut inside the next line; each seam alone, the others fixed
            const std::size_t a = base.find("BAR 1\nM @90") + 5, b = base.find("C2 4 E2 8") + 1;
            std::vector<StreamReply> v(3);
            v[0].text = base.substr(0, a);
            v[1].text = base.substr(a + 1, b - a - 1);
            v[2].text = base.substr(b);
            const Join j = joinContinued(v, "funk");
            check(j.resolved && j.text == base && j.seams.size() == 2 && j.seams[0].reading == "with_break" && j.seams[1].reading == "as_sent",
                  "three pieces: each seam is decided: " + j.unresolvedNote);
        }
        {  // MG-4199, research's exception: the last piece begins with the very first line of the whole reply and is a whole song
            const std::string opening = "Here is the groove chart.\n\n";
            const std::size_t cut = base.find("SECTION \"B\"");
            std::vector<StreamReply> v(2);
            v[0].text = opening + base.substr(0, cut + 12);  // its sections come again in the last piece
            v[1].text = opening + base;
            const Join again = joinContinued(v, "funk");
            check(again.resolved && again.rule == "restart" && again.text == v[1].text && again.setAside == std::vector<int>{1} && !again.joined,
                  "a real restart is taken alone, before the repeated sections are looked at: " + again.unresolvedNote);
            const Join turns = joinTurns({v[0].text, v[1].text});
            check(turns.resolved && turns.rule == "restart" && turns.text == v[1].text, "and so in joinTurns: " + turns.unresolvedNote);
            v[1].text = opening + base.substr(0, base.find("END OF SONG"));  // near miss: no END OF SONG
            check(!joinContinued(v, "funk").resolved && !joinTurns({v[0].text, v[1].text}).resolved &&
                      joinContinued(v, "funk").unresolvedNote.find("starts the reply again and is not a whole song") != std::string::npos,
                  "a restart without END OF SONG is held");
            v[1].text = "Here is another chart.\n\n" + base;  // the opening line differs: not this exception
            check(joinContinued(v, "funk").rule != "restart", "a different first line is no restart of the reply");
        }
        {  // the replay of 2026-12-22: the model's own BAR lines away from the seam, and note lines before the first BAR line
            const std::string again = swap(base, "BAR 2\nM @84 D2", "BAR 1\nM @84 D2");  // exports; no seam near it
            const Join away = joinContinued(pieces(again, "# played", 0, false), "funk");
            check(away.resolved && away.text == again, "a BAR that goes back away from every seam does not hold the song: " + away.unresolvedNote);
            const std::string implicit = swap(base, "BAR 1\nM @90 A1 4 C2 4 E2 8\n", "M @90 A1 4 C2 4 E2 8\n");  // bar 1 without its BAR line
            const Join first = joinContinued(pieces(implicit, "C2 4 E2 8", 1, false), "funk");
            check(first.resolved && first.text == implicit, "note lines before the first BAR line are bar 1: no gap before BAR 2: " + first.unresolvedNote);
            const Join atSeam = joinContinued(pieces(again, "BAR 1\nM @84", 3, false), "funk");
            check(!atSeam.resolved, "a BAR that goes back at the seam still holds the song");
            const std::string stutter = swap(base, "BAR 2\nM @84", "BAR 2\nBAR 2\nM @84");  // MG-4250: held before; two bars, as BARS says
            const Join same = joinContinued(pieces(stutter, "BAR 2\nBAR 2", 3, false), "funk");
            check(same.resolved && same.text == stutter, "an empty BAR line written twice at the seam loses nothing: " + same.unresolvedNote);
            std::vector<StreamReply> plan(2);
            plan[0].text = "# the plan, written first\n# then the chart";
            plan[1].text = base;
            check(joinContinued(plan, "funk").rule == "last_alone", "a first reply with no CHART and no SONG line, then the whole song: the song alone");
            // a cut between the CHART line and SONG is a seam, not a restart (the damage check found it)
            const std::string chart = "CHART 2\n" + base;
            const Join between = joinContinued(pieces(chart, "SONG ", 0, false), "funk");
            check(between.resolved && between.rule != "last_alone" && between.text == chart, "a cut between CHART and SONG joins: " + between.rule);
            const Join lost = joinContinued(pieces(chart, "\nSONG ", 0, true), "funk");
            check(lost.resolved && lost.text == chart && !lost.seams.empty() && lost.seams[0].reading == "with_break",
                  "and with its line break lost it is read with a break: " + lost.unresolvedNote);
        }
        {  // 60 whole characters on each side, never half a character
            auto v = pieces(swap(base, "# the groove", "# the gröövé gröövé gröövé gröövé gröövé gröövé gröövé gröövé"), "# played", 0, false);
            const Join j = joinContinued(v, "funk");
            check(j.resolved && !j.seams.empty() && (static_cast<unsigned char>(j.seams[0].before.front()) & 0xC0) != 0x80,
                  "the 60 characters before the seam start at a whole character");
        }
        // --- MG-4250: bars count as the chart reader counts them (made-up songs with the shapes of three real ones that were held for nothing)
        const auto bassSong = [](const std::string& metre, const std::string& pat, int bars) {
            const std::string n = std::to_string(bars);
            return "SONG \"Bars\"\nTEMPO 100\nMETRE " + metre + "\n\n" + pat + "\nSECTION \"A\" bars=" + n + "\n1-" + n + " bassA\n\nEND OF SONG\n";
        };
        {
            const std::string notes = "PAT bassA BASS\nM @90 A1 16\nM @88 C2 16\nM @92 D2 16\nM @86 E2 16\n", added = "N 13:2:E2:80\n";
            const std::string fourBars = bassSong("4/4", notes + "BAR 4\n" + added, 4);
            const std::string sevenEight = bassSong("7/8", "PAT bassA BASS\nM @90 A1 14 C2 14\nBAR 3\n" + added, 3);
            const std::string twice = bassSong("4/4", "PAT bassA BASS\nBAR 1\nM @90 A1 16\nBAR 2\nM @88 C2 16\nBAR 3\n# the same again\n\nBAR 3\nM @92 D2 16\n", 3);
            struct Whole {
                const char* what;
                const std::string& song;
                const char* marker;
                std::size_t off;
            };
            for (const Whole& w : {Whole{"four M lines and BAR 4, cut inside the BAR line", fourBars, "BAR 4", 2}, Whole{"cut before it", fourBars, "BAR 4", 0},
                                   Whole{"cut inside the fourth M line", fourBars, "E2 16", 2}, Whole{"7/8, an M line of 28 steps and BAR 3, cut inside the BAR line", sevenEight, "BAR 3", 2},
                                   Whole{"7/8, cut before it", sevenEight, "BAR 3", 0}, Whole{"BAR 3 twice with nothing between, cut inside the second", twice, "again\n\nBAR 3", 9},
                                   Whole{"cut inside the first", twice, "BAR 3", 2}}) {
                const Join j = joinContinued(pieces(w.song, w.marker, w.off, false), "funk");
                check(chartMidi(w.song, "funk") && j.resolved && j.joined && j.barRule && j.barRuleVersion == 3 && j.text == w.song,
                      std::string("a complete song is joined: ") + w.what + ": " + j.unresolvedNote);
            }
            const Join atEnd = joinContinued(pieces(twice, "BAR 3\n# the same", 6, false), "funk");
            check(atEnd.resolved && atEnd.text == twice, "cut at the line end between them: joined as it came: " + atEnd.unresolvedNote);
            // MG-4208 FR-002: the seam names the empty BAR line that was let stand; a song without one says nothing of it
            const auto marked = [](const Join& j) {
                for (const auto& s : j.seams)
                    if (s.note.find("an empty BAR line (line ") != std::string::npos && s.note.find("counted once") != std::string::npos) return true;
                return false;
            };
            for (const auto& [marker, off] : {std::pair<const char*, std::size_t>{"again\n\nBAR 3", 9}, {"BAR 3", 2}, {"BAR 3\n# the same", 6}}) {
                const Join j = joinContinued(pieces(twice, marker, off, false), "funk");
                check(j.resolved && marked(j), std::string("the seam names the empty BAR line counted once: ") + marker + ": " + j.unresolvedNote);
            }
            check(!marked(joinContinued(pieces(fourBars, "BAR 4", 2, false), "funk")), "no empty BAR line, no such mark");
            // other bar lengths: a pattern's own metre, a sum of metres, unit=, a repeated group; G and S lines; cut before the last BAR line
            for (const std::string& pat : {std::string("PAT bassA BASS metre=9/8\nM @90 A1 18 C2 18\n"), std::string("PAT bassA BASS metre=5/8+6/8\nM @90 A1 22\nM @90 C2 22\n"),
                                           std::string("PAT bassA BASS unit=2\nM @90 A1 8 C2 8\n"), std::string("PAT bassA BASS\nN 1:4:A1:90 17:4:C2:90\n"),
                                           std::string("PAT bassA BASS\nG x... .... x... .... | x... .... x... .... : A1\n"),
                                           std::string("PAT bassA BASS\nS A1 C2 D2 E2 A1 C2 D2 E2 | A1 C2 D2 E2 A1 C2 D2 E2 | A1 C2 D2 E2 A1 C2 D2 E2 | A1 C2 D2 E2 A1 C2 D2 E2\n")}) {
                for (const auto& [bar, good] : {std::pair{"BAR 3\n", true}, std::pair{"BAR 4\n", false}}) {
                    const Join j = joinContinued(pieces(bassSong("4/4", pat + bar + "N 1:2:E2:80\n", 4), bar, 0, false), "funk");
                    check(j.resolved == good && (good || j.unresolvedNote.find("bar rule 3: a bar may be missing at the seam before BAR 4") == 0),
                          "two bars are counted in " + pat.substr(0, pat.size() - 1) + " before " + bar + j.unresolvedNote);
                }
            }
            for (const auto& [bar, good] : {std::pair{"BAR 3\n", true}, std::pair{"BAR 4\n", false}}) {  // A lines: an anvil part, industrial only
                const std::string anvil = std::string("PAT bassA ANVIL\nA a... .... f... .... | a... .... f... ....\n") + bar + "A a... .... .... ....\n";
                const Join j = joinContinued(pieces(bassSong("4/4", anvil, 4), bar, 0, false), "industrial");
                check(j.resolved == good && (good || j.unresolvedNote.find("bar rule 3: a bar may be missing at the seam before BAR 4") == 0),
                      std::string("two bars are counted in an anvil part before ") + bar + j.unresolvedNote);
            }
            // MG-4253 at the count: at a join a drum row that stops inside a bar counts only its whole bars. Each held song would pass the rule
            // if the row were filled. Planted: readAtJoin without kJoinReading.
            const auto row = [](int halfSteps) { return "kick X" + std::string(static_cast<std::size_t>(halfSteps - 1), '.') + "\n"; };  // a bar has 32
            struct HalfRow {
                const char* what;
                std::string pat, marker;
                std::size_t off;
                int places;
                const char* why;  // "" = joined
            };
            for (const HalfRow& w : {HalfRow{"two bars, BAR 3", row(64) + "BAR 3\n" + row(32), "BAR 3", 0, 3, ""},
                                     HalfRow{"a bar and a half step, BAR 3", row(33) + "BAR 3\n" + row(32), "BAR 3", 0, 3, "a bar may be missing at the seam before BAR 3"},
                                     HalfRow{"two bars, BAR 3 twice", row(64) + "BAR 3\nBAR 3\n" + row(32), "BAR 3\nBAR 3", 8, 3, ""},
                                     HalfRow{"a bar and a half step, BAR 3 twice", row(33) + "BAR 3\nBAR 3\n" + row(32), "BAR 3\nBAR 3", 8, 3, "stands twice at the seam, after 1 bar"},
                                     HalfRow{"BAR 3 twice, two bars", row(64) + "BAR 3\nBAR 3\n" + row(64), "BAR 3\nBAR 3", 8, 4, ""},
                                     HalfRow{"BAR 3 twice, a bar and a half step", row(64) + "BAR 3\nBAR 3\n" + row(33), "BAR 3\nBAR 3", 8, 4,
                                             "the part has 3 bars, which its places don't confirm"}}) {
                const Join j = joinContinued(pieces(bassSong("4/4", "PAT bassA KIT unit=0.5\n" + w.pat, w.places), w.marker, w.off, false), "funk");
                const bool good = *w.why == '\0';
                check(j.resolved == good && j.unresolvedNote.find(w.why) != std::string::npos, std::string("half steps: ") + w.what + ": " + (j.resolved ? "taken" : j.unresolvedNote));
            }
            // damaged songs stay held; planted: the rule switched off
            struct Damaged {
                const char* what;
                std::string song;
                const char* marker;
                std::size_t off;
                const char* why;
            };
            for (const Damaged& w :
                 {Damaged{"BAR 6 after four bars", bassSong("4/4", notes + "BAR 6\n" + added, 6), "BAR 6", 0, "a bar may be missing at the seam before BAR 6"},
                  Damaged{"BAR 6 after four bars, inside the line", bassSong("4/4", notes + "BAR 6\n" + added, 6), "BAR 6", 2, "a bar may be missing at the seam before BAR 6"},
                  Damaged{"7/8 with one bar and BAR 3", bassSong("7/8", "PAT bassA BASS\nM @90 A1 14\nBAR 3\n" + added, 3), "BAR 3", 0, "a bar may be missing at the seam before BAR 3"},
                  Damaged{"BAR 2 with nothing before it", bassSong("4/4", "PAT bassA BASS\nBAR 2\n" + added, 2), "BAR 2", 0, "a bar may be missing at the seam before BAR 2"},
                  Damaged{"BAR 2 with nothing before it, cut right after the PAT line", bassSong("4/4", "PAT bassA BASS\nBAR 2\n" + added, 2), "BASS", 4,
                          "a bar may be missing at the seam before BAR 2"},  // planted: a PAT line on the seam is forgotten
                  Damaged{"BAR 3, notes and BAR 3 again", bassSong("4/4", "PAT bassA BASS\nBAR 3\nM @90 A1 16\nBAR 3\n" + added, 3), "16\nBAR 3", 5, "repeats a bar or goes back"},
                  Damaged{"BARS 8 and four bars", bassSong("4/4", "PAT bassA BASS\nBARS 8\nM @90 A1 16\nM @88 C2 16\nM @92 D2 16\nM @86 E2 16\n", 8), "M @86", 0,
                          "the last bar of PAT bassA may be missing"}}) {
                const Join j = joinContinued(pieces(w.song, w.marker, w.off, false), "funk");
                check(!j.resolved && j.text.empty() && j.barRuleVersion == 3 && j.unresolvedNote.find("bar rule 3: ") != std::string::npos &&
                          j.unresolvedNote.find(w.why) != std::string::npos,
                      std::string("held: ") + w.what + ": " + (j.resolved ? "taken" : j.unresolvedNote));
            }
            {  // the same cut with nothing lost: BAR 1 follows the PAT line
                const std::string song = bassSong("4/4", "PAT bassA BASS\nBAR 1\n" + added + "BAR 2\n" + added, 2);
                const Join j = joinContinued(pieces(song, "BASS", 4, false), "funk");
                check(j.resolved && j.barRule && j.text == song, "cut right after the PAT line, BAR 1 follows: " + j.unresolvedNote);
            }
            // The next reply writes the PAT line again: the first copy is taken out, and the cut still lies right behind the PAT line.
            // Planted: only a PAT line that was read as sent counts as a cut in its part.
            const auto again = [&](const std::string& pat, const std::string& block, std::size_t left, const std::string& lost, int bars) {
                const std::string song = bassSong("4/4", pat, bars);  // `block` ends at the cut and comes again; `left` characters of it are missing
                const std::size_t from = song.find(block), end = from + block.size();
                std::string rest = song.substr(end);
                if (!lost.empty()) rest.erase(rest.find(lost), lost.size());
                std::vector<StreamReply> v(2);
                v[0].text = song.substr(0, end - left);
                v[1].text = block + rest;
                return std::pair{song, joinContinued(v, "funk")};
            };
            const std::string barOne = "BAR 1\nM @90 A1 16\n", barTwo = "BAR 2\nM @88 C2 16\n", drumsBefore = "PAT kitA KIT\nkick X... .... X... ....\n\n";
            struct Again {
                const char* what;
                std::string pat, block;
                std::size_t left;
            };
            for (const Again& w : {Again{"the PAT line, whole", "PAT bassA BASS\n" + barOne + barTwo, "PAT bassA BASS\n", 0},
                                   Again{"the PAT line without its line break", "PAT bassA BASS\n" + barOne + barTwo, "PAT bassA BASS\n", 1},
                                   Again{"the PAT line, cut inside", "PAT bassA BASS\n" + barOne + barTwo, "PAT bassA BASS\n", 3},
                                   Again{"the PAT line and BARS", "PAT bassA BASS\nBARS 2\n" + barOne + barTwo, "PAT bassA BASS\nBARS 2\n", 0},
                                   Again{"a drum line above the PAT line", drumsBefore + "PAT bassA BASS\n" + barOne + barTwo,
                                         "kick X... .... X... ....\n\nPAT bassA BASS\n", 0}}) {
                const auto [song, whole] = again(w.pat, w.block, w.left, "", 2);
                check(whole.resolved && whole.barRule && whole.text == song && whole.seams.size() == 1 && whole.seams[0].kind == "repeat",
                      std::string("comes again, nothing lost: ") + w.what + ": " + whole.unresolvedNote);
                const Join lost = again(w.pat, w.block, w.left, barOne, 2).second;
                check(!lost.resolved && lost.text.empty() && lost.unresolvedNote.find("bar rule 3: a bar may be missing at the seam before BAR 2 of PAT bassA") == 0,
                      std::string("comes again and bar 1 is lost: ") + w.what + ": " + (lost.resolved ? "taken" : lost.unresolvedNote));
            }
            {  // the lost last bar of a part whose PAT and BARS lines come again
                const Join lost = again("PAT bassA BASS\nBARS 3\nM @90 A1 16\nM @88 C2 16\nM @92 D2 16\n", "PAT bassA BASS\nBARS 3\n", 0, "M @88 C2 16\n", 3).second;
                check(!lost.resolved && lost.unresolvedNote.find("the last bar of PAT bassA may be missing") != std::string::npos,
                      "PAT and BARS come again and a bar is lost: " + (lost.resolved ? std::string("taken") : lost.unresolvedNote));
            }
            {  // a third reply, cut inside a line, after the repeated PAT line
                const std::string song = bassSong("4/4", "PAT bassA BASS\n" + barOne + barTwo, 2);
                const std::size_t end = song.find("PAT bassA BASS\n") + 15, inside = song.find("M @88 C2") + 6;
                for (const bool lose : {false, true}) {
                    std::vector<StreamReply> v(3);
                    v[0].text = song.substr(0, end);
                    v[1].text = "PAT bassA BASS\n" + song.substr(end + (lose ? barOne.size() : 0), inside - end - (lose ? barOne.size() : 0));
                    v[2].text = song.substr(inside);
                    const Join j = joinContinued(v, "funk");
                    check(lose ? !j.resolved && j.unresolvedNote.find("a bar may be missing at the seam before BAR 2") != std::string::npos : j.resolved && j.text == song,
                          std::string("three replies, the PAT line comes again, ") + (lose ? "bar 1 lost: " : "nothing lost: ") + (j.resolved ? "taken" : j.unresolvedNote));
                }
            }
            {  // PAT names that differ only in upper and lower case are two parts (nine real songs have such names). Planted: the repeat is looked for without case.
                const std::string small = "PAT crashes BASS\n", big = "PAT cRashes BASS\n";
                const std::string song = bassSong("4/4", small + big + barOne + barTwo + "\nPAT bassA BASS\n" + barOne + barTwo, 2);
                const std::size_t at = song.find(big);
                std::vector<StreamReply> v(2);
                v[0].text = song.substr(0, at);
                v[1].text = song.substr(at);
                const Join j = joinContinued(v, "funk");
                check(j.resolved && j.text == song && j.seams.size() == 1 && j.seams[0].kind == "line_end",
                      "a PAT name in other case is no repeat, both lines stay: " + (j.resolved ? j.seams[0].kind : j.unresolvedNote));
            }
            for (const std::size_t left : {std::size_t{0}, std::size_t{1}, std::size_t{3}}) {  // the second reply is the whole song again: used alone, as before
                const std::string song = bassSong("4/4", "PAT bassA BASS\n" + barOne + barTwo, 2);
                std::vector<StreamReply> v(2);
                v[0].text = song.substr(0, song.find("PAT bassA BASS\n") + 15 - left);
                v[1].text = song;
                const Join j = joinContinued(v, "funk");
                check(j.resolved && j.rule == "last_alone" && j.text == song && j.setAside == std::vector<int>{1} && j.seams.empty(),
                      "a cut at a PAT line, then the whole song from SONG on: the second reply alone: " + j.unresolvedNote);
            }
            // A part that begins with the next text may start at any bar: a line lost at the cut would stand before its PAT line.
            const std::string later = "PAT leadA BASS\nBAR 1\n" + added + "\nPAT bassA BASS\nBAR 2\n" + added;
            for (const std::size_t off : {std::size_t{0}, std::size_t{1}}) {  // the first text ends without its last line break, or with it
                const std::string song = bassSong("4/4", later, 2);
                const Join j = joinContinued(pieces(song, "\nPAT bassA", off, false), "funk");
                check(j.resolved && j.text == song, "a part that begins right after the cut may start at BAR 2: " + j.unresolvedNote);
            }
            // The same BAR line twice at the seam: joined only when nothing is on it or between the two and the part has all its bars.
            const std::string one = "BAR 1\nM @90 A1 16\n", two = "BAR 2\nM @88 C2 16\n", pair = "BAR 3\nBAR 3\n", more = "M @92 D2 16\n";
            for (const auto& [what, pat, places] : {std::tuple{"BARS 3 and three bars", "BARS 3\n" + one + two + pair + more, 3}, std::tuple{"three bars placed on six", one + two + pair + more, 6},
                                                    std::tuple{"a comment on the line", one + two + "BAR 3 # again\nBAR 3\n" + more, 3}, std::tuple{"a fourth bar after them", one + two + pair + more + "BAR 4\n" + more, 4}}) {
                const std::string song = bassSong("4/4", "PAT bassA BASS\n" + pat, places);
                const Join j = joinContinued(pieces(song, "\nBAR 3\n", 3, false), "funk");
                check(j.resolved && j.text == song, std::string("BAR 3 twice, joined: ") + what + ": " + j.unresolvedNote);
            }
            for (const auto& [what, pat, places, why] :
                 {std::tuple{"notes between the two", one + two + "BAR 3\n" + more + "BAR 3\n" + more, 3, "repeats a bar or goes back"},  // only this condition holds it
                  std::tuple{"three times", one + two + "BAR 3\n" + pair + more, 3, "repeats a bar or goes back"},
                  std::tuple{"a bar too many before them", one + two + more + pair + more, 3, "stands twice at the seam, after 3 bars"},
                  std::tuple{"a bar too few before them", one + pair + more, 3, "stands twice at the seam, after 1 bar"},
                  std::tuple{"a bar too few for the place", one + two + pair + more, 4, "stands twice at the seam and the part has 3 bars, which its places don't confirm"},
                  std::tuple{"a bar too many for the place", one + two + pair + more + "BAR 4\n" + more, 3, "the part has 4 bars, which its places don't confirm"},
                  std::tuple{"a bar too few for BARS", "BARS 4\n" + one + two + pair + more, 4, "the last bar of PAT bassA may be missing"},
                  std::tuple{"a bar too many for BARS", "BARS 3\n" + one + two + pair + more + "BAR 4\n" + more, 4, "the part has 4 bars, not 3 as BARS says"},
                  std::tuple{"a gap after them", one + two + pair + more + "BAR 5\n" + more, 5, "a bar may be missing at the seam before BAR 5"}}) {
                const std::string song = bassSong("4/4", "PAT bassA BASS\n" + pat, places), marker = pat.find(pair) == std::string::npos ? more + "BAR 3" : pair;
                const Join j = joinContinued(pieces(song, marker.c_str(), marker.size() - 2, false), "funk");
                check(!j.resolved && j.unresolvedNote.find("bar rule 3: ") != std::string::npos && j.unresolvedNote.find(why) != std::string::npos,
                      std::string("BAR 3 twice, held: ") + what + ": " + (j.resolved ? "taken" : j.unresolvedNote));
            }
            {  // MG-4250 FR-013: a BARS line between the two is no blank line and no comment
                const Join j = joinContinued(pieces(bassSong("4/4", "PAT bassA BASS\n" + one + two + "BAR 3\nBARS 3\nBAR 3\n" + more, 3), "BARS 3\nBAR 3", 0, false), "funk");
                check(!j.resolved && j.unresolvedNote.find("repeats a bar or goes back") != std::string::npos,
                      "BAR 3 twice, held: a BARS line between the two: " + (j.resolved ? std::string("taken") : j.unresolvedNote));
            }
            for (const char* overlay : {"SWELL 1 40 > 120 16", "CC 11 1 40 > 120 16"}) {  // MG-4208 T004, T014: a line that sets something and writes no note
                const std::string song = bassSong("4/4", "PAT bassA BASS\n" + one + two + "BAR 3\n" + overlay + "\nBAR 3\n" + more, 3);
                const Join j = joinContinued(pieces(song, "120 16\nBAR 3", 10, false), "funk");
                check(!j.resolved && j.unresolvedNote.find("repeats a bar or goes back") != std::string::npos,
                      std::string("BAR 3 twice, held: ") + overlay + " between the two: " + (j.resolved ? std::string("taken") : j.unresolvedNote));
            }
            const std::string content = bassSong("4/4", "PAT bassA BASS\n" + one + two + "BAR 3\nBAR 3 A1\n" + more, 3);
            check(!joinContinued(pieces(content, "BAR 3\nBAR 3", 8, false), "funk").resolved, "BAR 3 twice, held: a chord on the second line");
            for (const char* d : {"industrial", "mixed", "unknown", ""})  // the lane is known in both dialects
                check(joinContinued(pieces(fourBars, "BAR 4", 0, false), d).resolved && !joinContinued(pieces(bassSong("4/4", notes + "BAR 6\n" + added, 6), "BAR 6", 0, false), d).resolved,
                      std::string("counted alike for the dialect \"") + d + "\"");
        }
        // --- MG-4251: five signs that a line was lost or doubled at a cut (made-up songs; planted: each check switched off)
        const auto sheet = [](const std::string& parts, const std::string& places, int bars = 4) {
            return "SONG \"Signs\"\nTEMPO 100\nMETRE 4/4\n\n" + parts + "\nSECTION \"A\" bars=" + std::to_string(bars) + "\n" + places + "\n\nEND OF SONG\n";
        };
        const std::string b1 = "BAR 1\nM @90 A1 16\n", b2 = "BAR 2\nM @88 C2 16\n", b3 = "BAR 3\nM @92 D2 16\n", b4 = "BAR 4\nM @86 E2 16\n", bass = "PAT bassA BASS\n";
        const std::string kick = "kick  X... .... ..x. .... | X... .... ..x. ....\n", snare = "snare .... x... .... x... | .... x... .... x...\n";
        struct Signs {
            const char* what;
            std::string song, marker;
            std::size_t off;
            std::string want;  // the checks found, in order; "" = none
        };
        const std::string threeBars = sheet(bass + b1 + b2 + b3, "1-4 bassA");
        const std::string neverPlaced = sheet(bass + b1 + b2 + "\nPAT spare BASS\n" + b1, "1-4 bassA");
        const std::string shortRow = sheet("PAT kitA KIT\n" + kick + "snare .... x... .... x...\n", "1-4 kitA");
        const std::string emptyBar = sheet(bass + b1 + "BAR 2\n" + b3 + b4, "1-4 bassA");
        const std::string noteTwice = sheet(bass + "BAR 1\nN 1:4:A1:90\nN 1:4:A1:90\n" + b2, "1-4 bassA");
        const std::vector<Signs> alone{{"3 bars on 4 bars", threeBars, "BAR 2", 0, "part_length"},
                                       {"a part that is never placed", neverPlaced, "BAR 2", 0, "unplaced_part"},
                                       {"rows of 32 and 16 steps", shortRow, "snare", 0, "drum_rows"},
                                       {"BAR 2 with nothing under it", emptyBar, "BAR 4", 0, "empty_bar"},
                                       {"the same N line twice", noteTwice, "BAR 2", 0, "line_twice"}};
        const std::vector<Signs> others{
            {"the last of 4 bars is lost at the end of its part", threeBars, "SECTION", 0, "part_length"},
            {"the last 2 of 4 bars are lost: 2 is a usual length", sheet(bass + b1 + b2, "1-4 bassA"), "SECTION", 0, ""},
            {"3 bars on 3 bars", sheet(bass + b1 + b2 + b3, "1-3 bassA", 3), "BAR 2", 0, ""},
            {"3 bars on 4 and on 6 bars", sheet(bass + b1 + b2 + b3, "1-4 bassA\n5-10 bassA", 10), "BAR 2", 0, ""},
            {"3 bars with BARS", sheet(bass + "BARS 3\n" + b1 + b2 + b3, "1-4 bassA"), "BAR 2", 0, ""},
            {"3 bars, only a loop", sheet(bass + b1 + b2 + b3, "1-4 bassA loop"), "BAR 2", 0, ""},
            {"3 bars with a metre of its own", sheet("PAT bassA BASS metre=4/4\n" + b1 + b2 + b3, "1-4 bassA"), "BAR 2", 0, ""},
            {"3 bars, placed once", sheet(bass + b1 + b2 + b3, "1-4 bassA once"), "BAR 2", 0, ""},
            {"3 bars, placed from bar 2", sheet(bass + b1 + b2 + b3, "1-4 bassA from=2"), "BAR 2", 0, ""},
            {"3 bars, placed without bar 2", sheet(bass + b1 + b2 + b3, "1-4 bassA skip=2"), "BAR 2", 0, ""},
            {"3 bars that another part copies", sheet(bass + b1 + b2 + b3 + "\nPAT copy = bassA\n", "1-4 bassA\n5-8 copy", 8), "BAR 2", 0, ""},
            {"3 bars away from the cut", sheet(bass + b1 + b2 + b3 + "\nPAT kitA KIT\n" + kick + snare, "1-4 bassA, kitA"), "snare", 0, ""},
            {"the part at the cut is never placed", neverPlaced, "PAT spare BASS\nBAR 1", 21, ""},
            {"the part that is never placed is copied", sheet(bass + b1 + b2 + "\nPAT spare BASS\n" + b1 + "\nPAT copy = spare\n", "1-4 bassA\n5-8 copy", 8), "BAR 2", 0, ""},
            {"rows of the same length", sheet("PAT kitA KIT\n" + kick + snare, "1-4 kitA"), "snare", 0, ""},
            {"a row with a repeat in brackets", sheet("PAT kitA KIT\nkick  X... .... ..x. ....\nhat   (x.x.)x4\nsnare .... x... .... x...\n", "1-4 kitA"), "snare", 0, ""},
            {"rows of other bars", sheet("PAT kitA KIT\nBAR 1\nkick X... .... ..x. ....\nBAR 2\n" + kick + "BAR 4\nkick X... .... ..x. ....\n", "1-4 kitA"), "BAR 2", 0, ""},
            {"a comment, then the bar", sheet(bass + b1 + "BAR 2\n# lower\nM @88 C2 16\n" + b3 + b4, "1-4 bassA"), "BAR 4", 0, ""},
            {"the empty BAR line twice at the cut", sheet(bass + b1 + "BAR 2\nBAR 2\nM @88 C2 16\n", "1-4 bassA"), "BAR 2\nBAR 2", 8, ""},
            {"two equal M lines", sheet(bass + "M @90 A1 16\nM @90 A1 16\n" + b3 + b4, "1-4 bassA"), "BAR 4", 0, ""},
            {"two N lines that differ", sheet(bass + "BAR 1\nN 1:4:A1:90\nN 5:4:A1:90\n" + b2, "1-4 bassA"), "BAR 2", 0, ""},
            {"one drum in two rows of the same bars", sheet("PAT kitA KIT\n" + kick + snare + kick, "1-4 kitA"), "snare", 0, "line_twice"},
            {"a cut in the header", threeBars, "TEMPO", 0, ""},
            {"a cut inside a section", threeBars, "1-4 bassA", 0, ""},
            {"a copied part at the cut", sheet(bass + b1 + b2 + b3 + "\nPAT copy = bassA\n", "1-4 bassA\n5-8 copy", 8), "SECTION", 0, ""},
            {"the same place twice at the cut", sheet(bass + b1 + b2 + b3 + b4, "1-4 bassA\n1-4 bassA"), "1-4 bassA\n1-4 bassA", 10, "line_twice"},
            {"a cut in the header, a part never placed", neverPlaced, "TEMPO", 0, "unplaced_part"},
            {"three signs", sheet(bass + b1 + "BAR 2\n" + b3 + "\nPAT spare BASS\n" + b1, "1-4 bassA"), "BAR 3", 0, "part_length unplaced_part empty_bar"}};
        const auto found = [](const JoinSigns& s) {
            std::string all;
            for (const auto& one : s.signs) all += (all.empty() ? "" : " ") + one.check;
            return s.checked ? all : std::string("not checked");
        };
        for (const auto* list : {&alone, &others})
            for (const Signs& w : *list) {
                const Join cut = joinContinued(pieces(w.song, w.marker, w.off, false), "funk");
                const JoinSigns s = joinSigns(cut, "funk");
                check(cut.resolved && cut.text == w.song && found(s) == w.want, std::string("signs: ") + w.what + ": \"" + found(s) + "\", not \"" + w.want + "\" " + cut.unresolvedNote);
                check(found(joinSigns(cut, "mixed")) == w.want, std::string("the same in a mixed run: ") + w.what);
            }
        const auto lineOf = [](const std::string& t, const std::string& s) { return static_cast<int>(1 + std::count(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(t.find(s)), '\n')); };
        for (const auto& [i, at] : {std::pair{0, "PAT bassA"}, std::pair{1, "PAT spare"}, std::pair{2, "snare"}, std::pair{3, "BAR 2"}}) {
            const Signs& w = alone[static_cast<std::size_t>(i)];
            const JoinSigns s = joinSigns(joinContinued(pieces(w.song, w.marker, 0, false), "funk"), "funk");
            check(s.signs.size() == 1 && s.signs[0].line == lineOf(w.song, at), std::string("the sign names the line of ") + at);
        }
        {  // the same sign twice in one part: the first place and the number of the others
            const JoinSigns s = joinSigns(joinContinued(pieces(sheet(bass + b1 + "BAR 2\nBAR 3\n" + b4, "1-4 bassA"), "BAR 4", 0, false), "funk"), "funk");
            check(s.signs.size() == 1 && s.signs[0].check == "empty_bar" && s.signs[0].note == "BAR 2 of part bassA has nothing under it; 1 more in this part",
                  "two empty bars are one sign: " + (s.signs.empty() ? found(s) : s.signs[0].note));
        }
        {  // three answers: every cut is looked at, not only the first or the last
            const std::string both = sheet(bass + b1 + b2 + b3 + "\nPAT kitA KIT\n" + kick + "snare .... x... .... x...\n", "1-4 bassA, kitA");
            std::vector<StreamReply> three(3);
            const std::size_t one = both.find("BAR 2"), other = both.find("snare");
            three[0].text = both.substr(0, one);
            three[1].text = both.substr(one, other - one);
            three[2].text = both.substr(other);
            const Join cut = joinContinued(three, "funk");
            const JoinSigns s = joinSigns(cut, "funk");
            check(cut.resolved && cut.seams.size() == 2 && found(s) == "part_length drum_rows", "a sign at each of two cuts: " + found(s) + " " + cut.unresolvedNote);
        }
        {  // a mixed run with a part that only the industrial dialect knows
            const std::string song = sheet("PAT padA PAD\n" + b1 + b2 + b3, "1-4 padA");
            const Join cut = joinContinued(pieces(song, "BAR 2", 0, false), "mixed");
            check(cut.resolved && found(joinSigns(cut, "mixed")) == "part_length" && found(joinSigns(cut, "")) == "part_length" && found(joinSigns(cut, "funk")) == "not checked",
                  "read as industrial in a mixed run: " + found(joinSigns(cut, "mixed")) + " " + cut.unresolvedNote);
        }
        {
            Join broken = joinContinued(pieces(threeBars, "BAR 2", 0, false), "funk");
            broken.text = swap(broken.text, "M @90 A1 16", "M @90 A1 sixteen");
            const JoinSigns s = joinSigns(broken, "funk");
            check(!s.checked && s.signs.empty(), "a text that does not read as a chart is not checked");
        }

        // through the runner: replied with the reading in the record, its own group in status, nothing sent again
        Arm carm = mockArm(root / "one-reading-arm");
        carm.allowContinuation = true;
        const auto v = pieces(base, "C2 4 E2 8", 1, false);
        auto line = [](const char* id, const std::string& text) {
            return std::string(R"({"type":"assistant","message":{"id":")") + id + R"(","content":[)" +
                   Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump() + R"(],"stop_reason":null,"usage":{"output_tokens":8}}})" "\n";
        };
        const std::string stream = line("a", v[0].text) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" +
                                   line("b", v[1].text) + R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n";
        Runner run;
        run.run = root / "one-reading";
        run.planted.answer = [&](int) {
            SendOutcome o = ok(v[1].text);
            o.response.stopReason = StopReason::EndTurn;
            o.rawStream = stream;
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        o.dialect = "funk";
        (void)run.go(carm, pool(1), o);
        const fs::path dir = run.run / "cells" / "001" / "attempt-1";
        const Json rec = readJson(dir / "record.json");
        const Json seam = rec["joined"]["seams"].isArray() && !rec["joined"]["seams"].asArray().empty() ? rec["joined"]["seams"].asArray()[0] : Json();
        check(rec["state"].asString() == "replied" && rec["continuation"]["rule"].asString() == "one_reading" && seam["kind"].asString() == "inside_line" &&
                  seam["reading"].asString() == "as_sent" && !seam["reason"].asString().empty() && !seam["before"].asString().empty() &&
                  !seam["after"].asString().empty() && readFile(dir / "joined.txt") == base && fs::exists(dir / "stream.jsonl") && fs::exists(dir / "reply.txt"),
              "the runner takes the one reading and records it: " + rec["code"].asString() + " " + rec["joined"].dump());
        check(rec["joined"]["bar_rule"].asBool() && rec["joined"]["bar_rule_version"].asInt() == 3, "the record names the version of the BAR rule");
        check(runStatus(run.run).value()["counts"]["joined_inside_line"].asInt() == 1, "factory status counts the group joined inside a line");
        const auto read = songText(dir, rec);
        check(read.ok() && !read.value().warnings.empty() && read.value().warnings[0].find("joined inside line") != std::string::npos,
              "the reader of the song names the seam and its reading");
        check(read.ok() && read.value().warnings[0].find("accepted by the BAR rule, version 3, not by a person") != std::string::npos, "and the version of the rule");
        {  // MG-4250 FR-016: a record that an earlier version judged keeps its number, and every reader names that number. Planted: today's number is shown.
            const std::string today = readFile(dir / "record.json");
            check(runStatus(run.run).value()["cells"].asArray()[0]["bar_rule_version"].asInt() == 3, "factory status names the version that judged the song");
            Json older = rec;
            older["joined"]["bar_rule_version"] = Json(2);
            const std::string stored = older.dump(1);
            writeFile(dir / "record.json", stored);
            const auto shown = songText(dir, readJson(dir / "record.json"));
            check(runStatus(run.run).value()["cells"].asArray()[0]["bar_rule_version"].asInt() == 2, "factory status names version 2 for a record that names 2");
            check(shown.ok() && shown.value().text == read.value().text && shown.value().warnings[0].find("accepted by the BAR rule, version 2, not by a person") != std::string::npos,
                  "a record of version 2 stays readable and keeps its number: " + (shown.ok() ? shown.value().warnings[0] : shown.error().message));
            check(readFile(dir / "record.json") == stored, "nothing in the record is rewritten");
            older["joined"].mutObject().erase("bar_rule_version");
            writeFile(dir / "record.json", older.dump(1));
            check(!runStatus(run.run).value()["cells"].asArray()[0].contains("bar_rule_version"), "a record without a number gets none");
            writeFile(dir / "record.json", today);
        }
        {  // MG-4250: held by the BAR rule: the note and the record name the version
            const auto lost = pieces(bassSong("4/4", "PAT bassA BASS\nM @90 A1 16\nBAR 3\nM @88 C2 16\n", 3), "BAR 3", 0, false);
            Runner gone;
            gone.run = root / "bar-lost";
            gone.planted.answer = [&](int) {
                SendOutcome x = ok(lost[1].text);
                x.response.stopReason = StopReason::EndTurn;
                x.rawStream = line("a", lost[0].text) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" + line("b", lost[1].text) +
                              R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n";
                return x;
            };
            (void)gone.go(carm, pool(1), o);
            const Json heldRec = readJson(gone.run / "cells" / "001" / "attempt-1" / "record.json");
            check(heldRec["state"].asString() == "held" && heldRec["joined"]["bar_rule_version"].asInt() == 3 && !heldRec["joined"].contains("bar_rule") &&
                      heldRec["joined"]["note"].asString().rfind("bar rule 3: a bar may be missing", 0) == 0,
                  "a song that the BAR rule holds names the version: " + heldRec["joined"].dump());
        }
        const fs::path requestFile = run.run / "cells" / "001" / "request.txt";
        {  // MG-4250 T032, FR-010: the bar rule leaves the request as it is: the same text and hash as with an arm that joins nothing, one send
           // each. Wrong programs: one that tells the model of the rule when songs may be joined, one that sends again after joining.
            Arm single = carm;
            single.allowContinuation = false;
            Runner plain;
            plain.run = root / "one-reading-whole";
            plain.planted.answer = [&](int) { return ok(base); };
            (void)plain.go(single, pool(1), o);
            const Json other = readJson(plain.run / "cells" / "001" / "attempt-1" / "record.json");
            const std::string asked = readFile(requestFile);
            check(!asked.empty() && asked == readFile(plain.run / "cells" / "001" / "request.txt"), "the request text of an arm that may join is that of one that may not");
            check(rec["request_sha256"].asString() == sha256Hex(asked) && other["request_sha256"].asString() == sha256Hex(asked), "and its hash is the text's own");
            check(run.planted.sends == 1 && plain.planted.sends == 1 && !fs::exists(run.run / "cells" / "001" / "attempt-2"), "one send, no second attempt");
        }
        const std::string askedBefore = readFile(requestFile);
        std::error_code timeError;  // an old time shows a second write also when it writes the same bytes
        fs::last_write_time(requestFile, fs::last_write_time(requestFile) - std::chrono::hours(48), timeError);
        const auto writtenAt = fs::last_write_time(requestFile);
        run.planted.sends = 0;
        (void)run.go(carm, pool(1), o);
        check(run.planted.sends == 0, "and it is not sent again");
        check(!timeError && fs::last_write_time(requestFile) == writtenAt, "a second run doesn't write the request file again");
        check(readFile(requestFile) == askedBefore && readJson(dir / "record.json")["request_sha256"].asString() == sha256Hex(askedBefore),
              "a second run leaves the request text and its hash");
        // MG-4250 FR-014: a song that only the program joined is named in the completion line until a person accepts it. Planted: not counted.
        const std::string whole = "completion: delivered 1 of 1 (100%); target 95% attended: met";
        check(completionLine(completion(run.run).value()) == whole + "; 1 of them was joined from several replies and not yet accepted by a person" &&
                  runStatus(run.run).value()["completion"]["joined_not_accepted"].asInt(-1) == 1,
              "the completion line names the joined song: " + completionLine(completion(run.run).value()));
        const auto accepted = acceptJoin(run.run, 1, sha256Hex(base), "Person", 1);
        check(accepted.ok() && completionLine(completion(run.run).value()) == whole && runStatus(run.run).value()["completion"]["joined_not_accepted"].asInt(-1) == 0,
              "after a person accepted it the line is as for any other song: " + (accepted.ok() ? completionLine(completion(run.run).value()) : accepted.error().message));

        // --- MG-4251: a sign is recorded and holds a song only when the arm names its check
        const Json& looked = rec["joined"]["checks"];
        check(looked["version"].asInt() == kJoinChecksVersion && looked["checked"].asBool() && looked["signs"].isArray() && looked["signs"].size() == 0 &&
                  looked["note"].asString().rfind("no sign of a lost line was found", 0) == 0 && rec["joined"].dump().find("complete") == std::string::npos,
              "a song without a sign: an empty list, and nothing says that it is complete: " + looked.dump());
        const auto noSign = songText(run.run / "cells" / "001" / "attempt-1", rec);
        check(noSign.ok() && !noSign.value().warnings.empty() &&
                  std::none_of(noSign.value().warnings.begin(), noSign.value().warnings.end(), [](const std::string& w) { return w.find("complete") != std::string::npos; }),
              "no warning of a joined song without a sign says that it is complete");
        const std::vector<std::string> allChecks(std::begin(kJoinChecks), std::end(kJoinChecks));
        for (std::size_t i = 0; i < alone.size(); ++i) {
            const std::string name = alone[i].want, song = alone[i].song;
            const auto two = pieces(song, alone[i].marker, alone[i].off, false);
            for (const std::string setting : {"none", "all", "others"}) {
                Arm chosen = carm;
                if (setting != "none") chosen.joinChecks = allChecks;
                if (setting == "others") chosen.joinChecks.erase(chosen.joinChecks.begin() + static_cast<std::ptrdiff_t>(i));
                Runner made;
                made.run = root / ("sign-" + name + "-" + setting);
                made.planted.answer = [&](int) {
                    SendOutcome x = ok(two[1].text);
                    x.response.stopReason = StopReason::EndTurn;
                    x.rawStream = line("a", two[0].text) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" + line("b", two[1].text) +
                                  R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n";
                    return x;
                };
                (void)made.go(chosen, pool(1), o);
                const fs::path at = made.run / "cells" / "001" / "attempt-1";
                const std::string stored = readFile(at / "record.json");
                const Json r = readJson(at / "record.json"), sign = r["joined"]["checks"]["signs"].size() == 1 ? r["joined"]["checks"]["signs"].asArray()[0] : Json();
                const bool held = setting == "all";
                const std::string what = "sign " + name + ", setting " + setting + ": ";
                check(sign["check"].asString() == name && sign["held"].isBool() && sign["held"].asBool() == held && sign["line"].asInt() > 0, what + "recorded: " + r["joined"].dump());
                check(r["state"].asString() == (held ? "held" : "replied") && readFile(at / (held ? "joined-held.txt" : "joined.txt")) == song &&
                          fs::exists(at / "stream.jsonl") && fs::exists(at / "reply.txt") && fs::exists(at / "joined.txt") != held,
                      what + (held ? "held; the joined text and both answers are kept" : "taken with the same text"));
                const auto warned = [&](const Result<SongText>& s) {
                    return s.ok() && std::any_of(s.value().warnings.begin(), s.value().warnings.end(),
                                                 [&](const std::string& w) { return w.rfind("join check " + name + ", line " + std::to_string(sign["line"].asInt()), 0) == 0; });
                };
                if (!held) {
                    check(warned(songText(at, r)), what + "the song has the warning");
                    continue;
                }
                check(r["code"].asString() == "factory.seam_unresolved" && !r["joined"]["resolved"].asBool(true) &&
                          r["joined"]["note"].asString().rfind("a line may be missing or doubled at the cut (join check " + name + ", line ", 0) == 0,
                      what + "the note names the check: " + r["joined"]["note"].asString());
                made.planted.sends = 0;
                (void)made.go(chosen, pool(1), o);
                check(made.planted.sends == 0, what + "nothing is sent again after the hold");
                const auto offer = offerJoin(made.run, 1);
                check(offer.ok() && offer.value().text == song && offer.value().why == r["joined"]["note"].asString() && offer.value().seams.size() == 1,
                      what + "the person sees the held text and why: " + (offer.ok() ? offer.value().why : offer.error().message));
                check(!acceptJoin(made.run, 1, std::string(64, 'a'), "Person", 1).ok() && acceptJoin(made.run, 1, sha256Hex(song), "Person", 1).ok() &&
                          readFile(at / "joined.txt") == song && readFile(at / "record.json") == stored,
                      what + "accepted as it was shown; the record stays");
                const auto after = songText(at, readJson(at / "record.json"));
                check(warned(after) && after.value().text == song && std::any_of(after.value().warnings.begin(), after.value().warnings.end(),
                                                                                [](const std::string& w) { return w.find("accepted by Person") != std::string::npos; }),
                      what + "after the acceptance the sign is still named, beside the person");
            }
        }
        {  // a changed held text is never offered
            const fs::path at = root / "sign-empty_bar-all" / "cells" / "001" / "attempt-1";
            fs::remove(at / "acceptance.json");
            fs::resize_file(at / "joined-held.txt", 10);
            check(!offerJoin(root / "sign-empty_bar-all", 1).ok(), "a changed joined-held.txt is not offered");
        }
        {  // a song in one piece has no such entry
            Runner single;
            single.run = root / "sign-one-piece";
            single.planted.answer = [&](int) { return ok(threeBars); };
            Arm chosen = carm;
            chosen.joinChecks = allChecks;
            (void)single.go(chosen, pool(1), o);
            const Json r = readJson(single.run / "cells" / "001" / "attempt-1" / "record.json");
            check(r["state"].asString() == "replied" && !r.contains("joined"), "a song in one piece is not checked");
        }
        {  // the last answer is the whole song: it stands alone and was not joined
            Runner again;
            again.run = root / "sign-last-answer";
            again.planted.answer = [&](int) {
                SendOutcome x = ok(threeBars);
                x.response.stopReason = StopReason::EndTurn;
                x.rawStream = line("a", threeBars.substr(0, threeBars.find("BAR 2"))) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" +
                              line("b", threeBars) + R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n";
                return x;
            };
            Arm chosen = carm;
            chosen.joinChecks = allChecks;
            (void)again.go(chosen, pool(1), o);
            const Json r = readJson(again.run / "cells" / "001" / "attempt-1" / "record.json");
            check(r["state"].asString() == "replied" && !r.contains("joined") && r["continuation"]["rule"].asString() == "last_alone",
                  "a last answer that is the whole song is not checked: " + r["state"].asString() + " " + r["continuation"]["rule"].asString());
        }


        // --- MG-4261: the cost that the route reported stands in the bench part too, from the same reading, whatever became of the song
        {
            const double none = -7, nan = std::nan("");
            struct CostCase { const char* name; double cost; bool good; bool number; };
            for (const CostCase& cc : {CostCase{"cost-ok", 0.25, true, true}, CostCase{"cost-zero", 0.0, true, true}, CostCase{"cost-none", none, true, false},
                                       CostCase{"cost-negative", -1.0, true, false}, CostCase{"cost-nan", nan, true, false}, CostCase{"cost-failed", 0.5, false, true}}) {
                Runner r;
                r.run = root / cc.name;
                r.planted.answer = [&](int) {
                    SendOutcome x = ok(threeBars);
                    if (!cc.good) {
                        x.response.ok = false;
                        x.response.text.clear();
                        x.response.failure = makeFailure(FailureKind::ServerError, "provider.http_500", "planted", 500);
                    }
                    if (cc.cost == none) x.costUsdEq.reset();
                    else x.costUsdEq = cc.cost;
                    return x;
                };
                (void)r.go(carm, pool(1), o);
                const Json stored = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
                const Json& est = stored["bench"]["estimate_usd"];
                check(stored["bench"].isObject() && est.dump() == stored["cost_usd_eq"].dump() && est.isNumber() == cc.number && (!cc.number || est.asDouble() == cc.cost) &&
                          stored["bench"]["charge"]["billed_usd"].dump() == Json(0.0).dump(),  // the practice service bills 0, whatever it reports
                      std::string("the reported cost in the bench part, ") + cc.name + ": " + stored["bench"].dump() + " " + stored["cost_usd_eq"].dump());
            }
        }

        {
            const Json b = benchPart(carm, "cli", "1", "h", "replied", "ok", 0.25, true), n = benchPart(carm, "cli", "1", "h", "replied", "ok", std::nullopt, true);
            check(b["estimate_usd"].asDouble() == 0.25 && b["charge"]["billed_usd"].isNull() && n["estimate_usd"].isNull() && n["charge"]["billed_usd"].isNull(),
                  "MG-4261: what Claude Code reported is an estimate, never a billed amount: " + b.dump());
        }

        // --- reading Claude Code's cell record leaves it as it is, with and without a stream
        for (const char* text : {R"({"model":"m","stream":{"cost_estimate_usd":0.25,"lines":3}})", R"({"model":"m"})", R"({"stream":{"error_key":"k","limit":{"kind":"session"}}})", "null"}) {
            const Json cell = Json::parse(text).value();
            const std::string before = cell.dump();
            const CliCellFacts told = cliCellFacts(cell);
            const Json& cellStream = cell["stream"];
            check(cell.dump() == before && told.costUsdEq.has_value() == cellStream["cost_estimate_usd"].isNumber() && told.costUsdEq.value_or(0.25) == 0.25 &&
                      told.limit.isObject() == cellStream["limit"].isObject() && told.errorKey == cellStream["error_key"].asString(),
                  std::string("the facts of a cell record, and no key is added: ") + text);
        }

        // --- MG-4210: the dialect of the plan
        const std::string plain = readFile(run.run / "run.json");
        check(!readJson(run.run / "run.json").contains("dialect"), "a dialect that is not given with --dialect (a pool's) is not written into the plan");
        auto files = [](const fs::path& d) {  // every file with its text
            std::map<std::string, std::string> all;
            for (const auto& e : fs::recursive_directory_iterator(d))
                if (e.is_regular_file()) all[fs::relative(e.path(), d).generic_string()] = readFile(e.path());
            return all;
        };
        auto cutRunner = [&](const char* name) {
            auto r = std::make_unique<Runner>();
            r->run = root / name;
            r->planted.answer = run.planted.answer;
            return r;
        };
        RunOptions plan;
        plan.jobs = 1;
        plan.dryRun = plan.replanCaps = true;
        plan.planDialect = "funk";
        RunOptions bare;
        bare.jobs = 1;
        auto kept = cutRunner("dialect-kept");
        const auto planned = kept->go(carm, pool(1), plan);
        check(planned.ok() && readJson(kept->run / "run.json")["dialect"].asString() == "funk", "factory plan writes the dialect into the plan");
        RunOptions planAgain = plan;
        planAgain.planDialect.clear();
        const std::string plannedBytes = readFile(kept->run / "run.json");
        const auto shown = kept->go(carm, pool(1), planAgain);
        check(shown.ok() && shown.value().planSha256 == planned.value().planSha256 && readFile(kept->run / "run.json") == plannedBytes && kept->planted.sends == 0,
              "factory plan again without a dialect shows the same plan");
        RunOptions wrong = bare;
        wrong.planDialect = "industrial";
        RunOptions wrongPlan = plan;
        wrongPlan.planDialect = "industrial";
        RunOptions wrongAgain = wrong;
        wrongAgain.rerunCell = 1;
        const auto before = files(kept->run);
        for (const RunOptions* w : {&wrong, &wrongPlan, &wrongAgain}) {
            const auto r = kept->go(carm, pool(1), *w);
            check(!r.ok() && r.error().code == "factory.dialect_changed" && r.error().message.find("approved with the dialect funk, not industrial") != std::string::npos &&
                      kept->planted.sends == 0 && files(kept->run) == before,
                  "another dialect than the approved one is refused; nothing is sent or changed");
        }
        const auto used = kept->go(carm, pool(1), bare);
        const Json keptRec = readJson(kept->run / "cells" / "001" / "attempt-1" / "record.json");
        check(used.ok() && used.value().planSha256 == planned.value().planSha256 && keptRec["state"].asString() == "replied" &&
                  readFile(kept->run / "cells" / "001" / "attempt-1" / "joined.txt") == readFile(dir / "joined.txt"),
              "a run without a dialect uses the planned one: the same joined text as with it: " + keptRec["joined"].dump());
        const auto label = envelope::readEnvelope(kept->run / "envelope.json");
        check(label.ok() && label.value()["label"]["dialect"].asString() == "funk", "the summary file of the run names the planned dialect");
        RunOptions same = bare;
        same.planDialect = "funk";
        same.rerunCell = 1;
        const auto again = kept->go(carm, pool(1), same);
        RunOptions bareAgain = bare;
        bareAgain.rerunCell = 1;
        const auto third = kept->go(carm, pool(1), bareAgain);
        check(again.ok() && third.ok() && readJson(kept->run / "cells" / "001" / "attempt-3" / "record.json")["state"].asString() == "replied",
              "the same dialect runs, and a rerun without one uses the planned one");

        auto old = cutRunner("dialect-none");
        RunOptions planOld = plan;
        planOld.planDialect.clear();
        const auto oldPlan = old->go(carm, pool(1), planOld);
        check(oldPlan.ok() && readFile(old->run / "run.json") == plain, "a plan without a dialect is byte for byte as before");
        const auto extended = old->go(carm, pool(1), plan);
        check(!extended.ok() && extended.error().code == "factory.dialect_changed" && extended.error().message.find("give --dialect at factory run") != std::string::npos &&
                  readFile(old->run / "run.json") == plain,
              "factory plan does not add a dialect to an older plan");
        const auto silent = old->go(carm, pool(1), bare);
        const Json heldRec = readJson(old->run / "cells" / "001" / "attempt-1" / "record.json");
        check(silent.ok() && silent.value().planSha256 == oldPlan.value().planSha256 && heldRec["state"].asString() == "held" &&
                  heldRec["code"].asString() == "factory.seam_unresolved" && heldRec["joined"]["note"].asString().find("no dialect was given to read the cut against (funk, industrial or mixed); give --dialect at the next factory run or factory rerun") != std::string::npos,
              "an old plan runs as today and the held cut names the missing dialect: " + heldRec["joined"].dump());
        RunOptions named = same;
        const auto late = old->go(carm, pool(1), named);
        check(late.ok() && late.value().planSha256 == oldPlan.value().planSha256 &&
                  readJson(old->run / "cells" / "001" / "attempt-2" / "record.json")["state"].asString() == "replied" && readFile(old->run / "run.json") == plain,
              "a dialect given at the run is used with an old plan, and the plan stays as it is");
        // FR-010: all runs of a plan without a dialect read their songs in the first one given. Planted: the kept dialect is not looked at.
        check(readJson(old->run / "dialect.json")["dialect"].asString() == "funk", "the run folder keeps the dialect that was given at the run");
        const auto beforeOther = files(old->run);
        RunOptions other = wrongAgain, otherRun = wrong;
        const int sentBefore = old->planted.sends;
        for (const RunOptions* w : {&other, &otherRun}) {
            const auto r = old->go(carm, pool(1), *w);
            check(!r.ok() && r.error().code == "factory.dialect_changed" && r.error().message.find("read its songs in the dialect funk, not industrial") != std::string::npos &&
                      old->planted.sends == sentBefore && files(old->run) == beforeOther,
                  "a second dialect for a plan without one is refused; nothing is sent or changed: " + (r.ok() ? std::string("ran") : r.error().message));
        }
        const auto noWord = old->go(carm, pool(1), bareAgain);
        const auto keptLabel = envelope::readEnvelope(old->run / "envelope.json");
        check(noWord.ok() && readJson(old->run / "cells" / "001" / "attempt-3" / "record.json")["state"].asString() == "replied" && keptLabel.ok() &&
                  keptLabel.value()["label"]["dialect"].asString() == "funk" && readFile(old->run / "run.json") == plain,
              "a later run without a dialect uses the kept one, and the summary file names it");
        {  // a folder that an older program ran with --dialect: only its summary file names the dialect
            fs::remove(old->run / "dialect.json");
            const auto r = old->go(carm, pool(1), other);
            check(!r.ok() && r.error().code == "factory.dialect_changed" && !fs::exists(old->run / "dialect.json"), "an older run's dialect is read from its summary file");
        }
        for (const char* bad : {"{", "", "{}", R"({"dialect":"jazz"})", R"({"dialect":7})"}) {  // it cannot be read: refused by name, never taken for "no dialect"
            writeFile(old->run / "dialect.json", bad);
            const auto beforeBad = files(old->run);
            const int sent = old->planted.sends;
            RunOptions funkAgain = same;
            for (const RunOptions* w : {&bare, &bareAgain, &funkAgain}) {
                const auto r = old->go(carm, pool(1), *w);
                check(!r.ok() && r.error().code == "factory.dialect_unreadable" && old->planted.sends == sent && files(old->run) == beforeBad,
                      std::string("dialect.json cannot be read, nothing is sent or changed: ") + bad);
            }
        }
        check(!fs::exists(kept->run / "dialect.json") && !fs::exists(run.run / "dialect.json"), "a plan with a dialect and a pool's dialect need no such file");

        for (const char* planDialect : {"", "funk"}) {  // planted: the plan read with [] on a changeable object, which adds an empty "dialect" (factory.mixed)
            auto stopped = cutRunner(*planDialect ? "stopped-funk" : "stopped-none");
            stopped->planted.answer = [&](int) { return ok(base); };
            RunOptions p = plan;
            p.planDialect = planDialect;
            const auto first = stopped->go(carm, pool(2), p);
            const std::string bytes = readFile(stopped->run / "run.json");
            RunOptions one = bare;
            one.capCells = 1;
            const auto paused = stopped->go(carm, pool(2), one);
            const int sent = stopped->planted.sends;
            const auto on = stopped->go(carm, pool(2), bare);
            check(first.ok() && paused.ok() && paused.value().code == "factory.cap" && sent == 1 && on.ok() && on.value().state == "done" &&
                      on.value().planSha256 == first.value().planSha256 && stopped->planted.sends == 2 && readFile(stopped->run / "run.json") == bytes,
                  std::string("a run stopped after one song goes on with the same plan, dialect \"") + planDialect + "\": " + (on.ok() ? on.value().state : on.error().code));
        }

        // MG-3912 FR-023: a person accepts what the runner joined, also when it added a line break or took a repeat out
        std::vector<StreamReply> twice = pieces(base, "C2 4 E2 8", 1, false);
        twice[1].text = base.substr(base.rfind('\n', twice[0].text.size()) + 1);  // the cut line comes again, whole
        const std::string part = twice[0].text.substr(twice[0].text.rfind('\n') + 1);
        for (const auto& [name, texts] : std::map<std::string, std::vector<StreamReply>>{{"break", pieces(base, "BAR 1\nM @90", 5, true)}, {"repeat", twice}}) {
            Runner made;
            made.run = root / ("accept-" + name);
            made.planted.answer = [&, texts = texts](int) {
                SendOutcome out = ok(texts[1].text);
                out.response.stopReason = StopReason::EndTurn;
                out.rawStream = line("a", texts[0].text) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" +
                                line("b", texts[1].text) + R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n";
                return out;
            };
            (void)made.go(carm, pool(1), o);
            const fs::path at = made.run / "cells" / "001" / "attempt-1";
            const std::string record = readFile(at / "record.json"), sha = sha256Hex(base);
            check(readJson(at / "record.json")["joined"]["sha256"].asString() == sha, name + ": the runner joined the whole song: " + readJson(at / "record.json")["joined"].dump());
            const auto offer = offerJoin(made.run, 1);
            check(offer.ok() && offer.value().text == base && offer.value().sha256 == sha && offer.value().seams.size() == 1 &&
                      offer.value().seams[0].note.find("<<SEAM>>") != std::string::npos &&
                      (name == "break" || offer.value().seams[0].note.find("taken out: " + part) != std::string::npos),
                  name + ": the person sees the seam: " + (offer.ok() ? offer.value().seams[0].note : offer.error().message));
            check(!acceptJoin(made.run, 1, std::string(64, 'a'), "Person", 1).ok() && !fs::exists(at / "acceptance.json"), name + ": another sha256 accepts nothing");
            check(acceptJoin(made.run, 1, sha, "Person", 1).ok() && readFile(at / "joined.txt") == base && readFile(at / "record.json") == record,
                  name + ": accepted; the text and the record stay");
            const auto song = songText(at, readJson(at / "record.json"));
            check(song.ok() && song.value().warnings.size() == 1 && song.value().warnings[0].find("accepted by Person") != std::string::npos &&
                      (name == "break" || song.value().warnings[0].find(part) != std::string::npos),
                  name + ": every later step names the person, and the lines that were taken out: " +
                      (song.ok() && !song.value().warnings.empty() ? song.value().warnings[0] : std::string("no warning")));
        }
        fs::resize_file(root / "accept-repeat" / "cells" / "001" / "attempt-1" / "joined.txt", 10);
        check(!offerJoin(root / "accept-repeat", 1).ok(), "a changed joined.txt is not offered");
    }

    // --- MG-4227: Offline while a batch runs
    const auto offline = [](bool started) {
        SendOutcome o = failed(started ? FailureKind::Offline : FailureKind::PolicyRefused, "net.offline", "networking is off");
        o.reachedModel = started;
        return o;
    };
    {  // a call that Offline stopped after its program had started: it may be charged, and the batch pauses
        Runner r;
        r.run = root / "offline_stopped";
        r.planted.answer = [&](int n) { return n == 2 ? offline(true) : ok("x"); };
        RunOptions o;
        o.jobs = 1;  // the default is 8 at once
        auto res = r.go(arm, pool(4), o);
        const Json rec = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "uncertain" && rec["class"].asString() == "offline_stopped" && rec["code"].asString() == "net.offline",
              "MG-4227: a call stopped by Offline after its start is uncertain, not failed: " + rec["state"].asString() + " " + rec["class"].asString());
        check(rec["next_action"].asString().find("may be charged") != std::string::npos &&
                  rec["next_action"].asString().find("factory rerun --cell 2") != std::string::npos,
              "MG-4227: its next action says that it may be charged: " + rec["next_action"].asString());
        check(res.ok() && res.value().state == "paused" && res.value().code == "net.offline" && res.value().exitCode == 4 && r.planted.sends == 2,
              "MG-4227: the batch pauses at it; sends " + std::to_string(r.planted.sends));
        const auto s = cellStates(r.run).value();
        check(s[2].state == "pending" && s[3].state == "pending", "MG-4227: the songs after it are not marked");
        auto again = r.go(arm, pool(4), o);  // the person starts it again
        check(again.ok() && r.planted.sends == 4 && cellStates(r.run).value()[1].attempt == 1 && cellStates(r.run).value()[1].state == "uncertain",
              "MG-4227: a new start sends songs 3 and 4 and never resends song 2");
    }
    {  // Offline between the runner's look and the start: nothing was sent, the batch pauses at that song
        Runner r;
        r.run = root / "offline_refused";
        r.planted.answer = [&](int n) { return n == 2 ? offline(false) : ok("x"); };
        RunOptions o;
        o.jobs = 1;  // the default is 8 at once
        auto res = r.go(arm, pool(4), o);
        const Json rec = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        check(rec["state"].asString() == "refused" && rec["class"].asString() == "offline" &&
                  rec["next_action"].asString().find("may be charged") == std::string::npos,
              "MG-4227: a send refused before its start is refused and not called charged: " + rec["state"].asString());
        check(res.ok() && res.value().state == "paused" && res.value().code == "net.offline" && r.planted.sends == 2,
              "MG-4227: the batch pauses at the first refused send; sends " + std::to_string(r.planted.sends));
        const auto s = cellStates(r.run).value();
        check(s[2].state == "pending" && s[3].state == "pending", "MG-4227: the remaining songs are not marked failed");
    }
    for (const bool started : {true, false}) {  // MG-4279: "Local only" follows the rules of Offline, under its own name
        Runner r;
        r.run = root / (started ? "local_only_stopped" : "local_only_refused");
        r.planted.answer = [&](int n) {
            if (n != 2) return ok("x");
            SendOutcome o = failed(started ? FailureKind::Offline : FailureKind::PolicyRefused, "net.local_only", "the network mode is Local only");
            o.reachedModel = started;
            return o;
        };
        RunOptions o;
        o.jobs = 1;
        auto res = r.go(arm, pool(4), o);
        const Json rec = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        const std::string next = rec["next_action"].asString();
        check(rec["state"].asString() == (started ? "uncertain" : "refused") && rec["code"].asString() == "net.local_only",
              "MG-4279: the song's state under Local only: " + rec["state"].asString() + " " + rec["code"].asString());
        check(next.find("Approved remote") != std::string::npos && (next.find("may be charged") != std::string::npos) == started,
              "MG-4279: its next action names the way out, and a charge only when it had started: " + next);
        check(res.ok() && res.value().state == "paused" && res.value().code == "net.local_only" && res.value().exitCode == 4 && r.planted.sends == 2,
              "MG-4279: the batch pauses by name; sends " + std::to_string(r.planted.sends));
        const auto s = cellStates(r.run).value();
        check(s[2].state == "pending" && s[3].state == "pending", "MG-4279: the remaining songs are not marked failed");
    }
    {  // Offline seen by the runner before a send: no song is touched and the usage is not read (a read starts Claude Code)
        Runner r;
        r.run = root / "offline_held";
        r.planted.subscription = true;
        std::atomic<bool> off{false};
        r.planted.answer = [&](int) {
            off = true;  // chosen while song 1 is written; its answer still comes whole
            return ok("SONG \"x\"\n");
        };
        r.planted.hold = [&]() -> std::optional<Error> {
            if (!off) return std::nullopt;
            return Error{"net.offline", "networking is off"};
        };
        RunOptions plan;
        plan.dryRun = true;
        auto planned = r.go(arm, pool(3), plan);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-4227: consent");
        RunOptions o;
        o.jobs = 1;
        int reads = 0;
        o.usage = [&]() -> std::optional<UsageReading> {
            ++reads;
            if (off) return std::nullopt;  // as the studio's reader: refused while Offline
            return UsageReading{10, 20, r.clock, "reader"};
        };
        auto res = r.go(arm, pool(3), o);
        const auto s = cellStates(r.run).value();
        check(s[0].state == "replied", "MG-4227: the answer that came whole is kept: " + s[0].state);
        check(res.ok() && res.value().state == "paused" && res.value().code == "net.offline" && res.value().exitCode == 4 && r.planted.sends == 1,
              "MG-4227: the batch pauses by name: " + (res.ok() ? res.value().code : res.error().code));
        check(!fs::exists(r.run / "cells" / "002" / "attempt-1"), "MG-4227: song 2 has no attempt");
        check(readFile(r.run / "status.json").find("start it again") != std::string::npos, "MG-4227: the pause says that only a new start goes on");
        const int before = reads;
        auto still = r.go(arm, pool(3), o);  // started again while still Offline
        check(still.ok() && still.value().code == "net.offline" && reads == before && r.planted.sends == 1,
              "MG-4227: while Offline a new start reads no usage and sends nothing");
        off = false;
        r.clock += 5;
        r.planted.answer = [](int) { return ok("x"); };
        auto on = r.go(arm, pool(3), o);
        check(on.ok() && r.planted.sends >= 2 && cellStates(r.run).value()[1].state == "replied", "MG-4227: online again, a new start goes on");
    }

    // --- join_turns
    {
        Join rep = joinTurns({"SONG \"a\"\nTEMPO 100\nG A1 B1 C", "TEMPO 100\nG A1 B1 C2 D2\nEND OF SONG"});
        check(rep.resolved && rep.seams.size() == 1 && rep.seams[0].kind == "repeat" &&
                  rep.text == "SONG \"a\"\nTEMPO 100\nG A1 B1 C2 D2\nEND OF SONG",
              "repeat seam removes the repeated lines");
        Join cut = joinTurns({"G A1 B1 C", "#4 D2\nEND OF SONG"});
        check(cut.resolved && cut.seams[0].kind == "cut_line" && cut.text == "G A1 B1 C#4 D2\nEND OF SONG", "cut line joined");
        Join line = joinTurns({"SONG \"a\"\n", "SECTION A"});
        check(line.resolved && line.seams[0].kind == "line_end", "line end seam");
        Join empty = joinTurns({"SONG \"a\"\nEND OF SONG\n", "   \n"});
        check(empty.resolved && !empty.joined && empty.seams.empty() && empty.text == "SONG \"a\"\nEND OF SONG\n", "a turn with no text is not a seam");
        Join held = joinTurns({"G A1 B1 ", "C2 D2"});
        check(!held.resolved && held.text.empty(), "a cut after a space is held");
        const std::string stream =
            R"({"type":"assistant","message":{"content":[{"type":"text","text":"one"}]}})" "\n"
            R"({"type":"assistant","message":{"content":[{"type":"tool_use","name":"x"}]}})" "\n"
            R"({"type":"assistant","message":{"content":[{"type":"text","text":"two"}]}})" "\n"
            R"({"type":"result","result":"two"})" "\n";
        auto t = assistantTurnTexts(stream);
        check(t.size() == 2 && t[0] == "one" && t[1] == "two", "assistant text turns read from the stream");
    }

    // --- MG-3386: a replied cell whose reply file is gone or changed is incomplete; reading writes nothing; reopening sends nothing
    {
        // Every file of the folder with its size and time, to show that reading the status changes nothing.
        const auto listing = [](const fs::path& dir) {
            std::map<std::string, std::pair<std::uintmax_t, fs::file_time_type>> l;
            for (const auto& e : fs::recursive_directory_iterator(dir))
                if (e.is_regular_file()) l[fs::relative(e.path(), dir).generic_string()] = {e.file_size(), e.last_write_time()};
            return l;
        };
        const auto stateText = [](const CellState& c) { return c.state + "|" + c.code + "|" + c.cls + "|" + c.nextAction; };
        Runner r;
        r.run = root / "reply_missing";
        r.planted.answer = [](int n) { return ok("SONG \"" + std::to_string(n) + "\"\nEND OF SONG\n"); };
        auto first = r.go(arm, pool(4));
        check(first.ok() && first.value().state == "done" && r.planted.sends == 4, "MG-3386: four cells replied");
        const auto reply = [&](int n) { return r.run / "cells" / ("00" + std::to_string(n)) / "attempt-1" / "reply.txt"; };
        const std::string before = stateText(cellStates(r.run).value()[3]);
        // reply_missing: cell 1's reply deleted
        fs::remove(reply(1));
        // reply_differs: one byte of cell 2's reply changed
        std::string two = readFile(reply(2));
        two[0] = two[0] == 'X' ? 'Y' : 'X';
        writeFile(reply(2), two);
        // held_missing: cell 3 held (seam unresolved) and its reply deleted
        Json rec3 = readJson(reply(3).parent_path() / "record.json");
        rec3["state"] = Json("held");
        writeFile(reply(3).parent_path() / "record.json", rec3.dump());
        fs::remove(reply(3));
        const auto files = listing(r.run);
        const auto states = cellStates(r.run).value();
        check(states[0].state == "incomplete" && states[0].code == "factory.reply_missing" && states[0].cls == "incomplete" &&
                  states[0].nextAction == "the reply file is missing; factory rerun --cell 1 makes a new attempt",
              "MG-3386 reply_missing: incomplete with its code and advice (" + stateText(states[0]) + ")");
        check(states[1].state == "incomplete" && states[1].code == "factory.reply_differs" &&
                  states[1].nextAction == "the reply file was changed; factory rerun --cell 2 makes a new attempt",
              "MG-3386 reply_differs: incomplete (" + stateText(states[1]) + ")");
        check(states[2].state == "incomplete" && states[2].code == "factory.reply_missing", "MG-3386 held_missing: a held cell without its reply is incomplete");
        check(stateText(states[3]) == before && states[3].state == "replied", "MG-3386 reply_present: a matching reply stays replied, unchanged");
        check(listing(r.run) == files, "MG-3386: reading the status writes, moves and deletes nothing");
        // reopen_no_send: cell 4 left sending as attempt 2; the runner starts again on the folder and sends nothing.
        const Json pin = readJson(r.run / "run.json");
        writeFile(r.run / "cells" / "004" / "attempt-2" / "record.json",
                  Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("sending")}, {"attempt", Json(2)}, {"started_at", Json(r.clock - 100)},
                                  {"request_sha256", pin["cells"].asArray()[3]["request_sha256"]}}).dump());
        const int sent = r.planted.sends;
        auto again = r.go(arm, pool(4));
        check(again.ok() && r.planted.sends == sent, "MG-3386 reopen_no_send: nothing is sent for uncertain, incomplete or completed cells");
        check(again.ok() && again.value().state == "incomplete" && again.value().code == "factory.uncertain" && again.value().exitCode == 3 &&
                  again.value().message.rfind("4 cells are pending, uncertain, refused, failed or incomplete", 0) == 0,
              "MG-3386: the run is not done and counts the open cells (" + (again.ok() ? again.value().message : again.error().message) + ")");
        const auto after = cellStates(r.run).value();
        check(after[0].attempt == 1 && after[1].attempt == 1 && after[2].attempt == 1 && after[3].attempt == 2, "MG-3386: attempt numbers unchanged");
        check(after[0].nextAction.find("factory rerun --cell 1") != std::string::npos && after[1].nextAction.find("factory rerun --cell 2") != std::string::npos &&
                  after[3].nextAction.find("factory rerun --cell 4") != std::string::npos,
              "MG-3386: each open cell names factory rerun --cell N");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_run_check: OK\n");
    return failures == 0 ? 0 : 1;
}
