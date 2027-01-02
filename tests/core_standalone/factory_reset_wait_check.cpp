// MG-3910 Qt-free check of `--wait-for-reset` over a planted subscription route, planted usage readings and a planted
// clock (no program is started, no model is called, no connection is opened). Each case plants one fault or one reset and
// counts the sends, the usage readings and the attempts on disk. Spec: specs/3910-mg-3910-factory-wait-for-reset.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/consent_withdrawals.h"

namespace {

// MG-4369: a run and its consent name the same program sum; an empty or "unknown" sum never matches (consent.stale binary).
const std::string kTestProgramSha256(64, 'e');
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
    std::ofstream(p, std::ios::binary) << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) { return Json::parse(readFile(p)).value(); }
int countOf(const std::string& text, const std::string& part) {
    int n = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}

constexpr std::int64_t kStart = 1800000000;

// One planted run: the usage readings come from `figures(call)` (call 1, 2, ...), the clock moves on at every look.
struct Rig {
    fs::path run;
    Arm arm;
    std::vector<Cell> cells;
    std::atomic<std::int64_t> clock{kStart};
    // MG-5245: seconds per look: few while songs start, so that the lock is no older than the few seconds that the looks really take; more
    // while the run waits for a reset.
    std::int64_t step = 5, waitStep = 15;
    std::atomic<bool> waiting{false};
    std::function<void(std::int64_t)> onClock;  // sees every time
    std::function<std::optional<UsageReading>(int call)> figures;
    std::vector<std::int64_t> readAt;  // when each reading was asked for
    std::function<SendOutcome(int cell)> answer;
    std::vector<int> sent;  // cell numbers in the order they were sent
    std::vector<std::string> printed;
    std::function<void(const std::string&)> onPrint;  // MG-4562
    std::atomic<bool> offline{false};                  // MG-4562: the route may send nothing now
    std::mutex m;
    std::string planSha;

    Rig(const fs::path& root, const std::string& name, int n, double pointsPerSong = 0) : run(root / name) {
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        Json planned(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}});
        if (pointsPerSong > 0) {  // MG-4573
            planned["pause_limit"] = Json(95);
            planned["usage_points_per_song"] = Json(pointsPerSong);
        }
        arm = parseArm(planned, root).value();
        for (int i = 1; i <= n; ++i) cells.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
        answer = [](int) {
            SendOutcome o;
            o.response.ok = true;
            o.response.text = "x";
            return o;
        };
        RunOptions plan;
        plan.dryRun = true;
        planSha = go(plan).value().planSha256;
        approve();
    }
    void approve() { check(writeConsent(run, planSha, clock, kTestProgramSha256).ok(), "consent recorded"); }
    std::int64_t tick() {
        const std::int64_t t = clock += waiting ? waitStep : step;
        if (onClock) onClock(t);
        return t;
    }
    Result<RunResult> go(RunOptions o);
    // A run with the flag, one job and the default interval; `change` alters the options first.
    Result<RunResult> wait(const std::function<void(RunOptions&)>& change = {}) {
        RunOptions o;
        o.waitForReset = true;
        o.jobs = 1;
        o.resetTickMs = 1;
        if (change) change(o);
        o.usage = [this]() -> std::optional<UsageReading> {
            int call = 0;
            {
                std::lock_guard<std::mutex> lock(m);
                readAt.push_back(clock);
                call = static_cast<int>(readAt.size());
            }
            return figures(call);
        };
        return go(o);
    }
    UsageReading reading(double weekly, double fiveHour = 10) const { return UsageReading{fiveHour, weekly, clock, "reader"}; }
    std::string events() const { return readFile(run / "events.log"); }
    int attempts() const { return static_cast<int>(startedSends(run)); }
    Json record(int cell, int attempt = 1) const {
        return readJson(run / "cells" / ("00" + std::to_string(cell)) / ("attempt-" + std::to_string(attempt)) / "record.json");
    }
};

class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Rig& r) : r_(r) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::optional<Error> sendHold() const override {
        if (!r_.offline) return std::nullopt;
        return Error{"net.offline", "networking is off"};
    }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            Rig& r;
            explicit Sender(Rig& rig) : r(rig) {}
            SendOutcome send(const StructuredRequest& req, const fs::path&) override {
                int number = 0;
                for (const auto& c : r.cells)
                    if (cellRequestText(c).value() == req.turns.front().text) number = c.number;
                {
                    std::lock_guard<std::mutex> lock(r.m);
                    r.sent.push_back(number);
                }
                return r.answer(number);  // not under the lock: eight songs answer at once (MG-4810)
            }
        };
        return std::make_unique<Sender>(r_);
    }

private:
    Rig& r_;
};

Result<RunResult> Rig::go(RunOptions o) {
    o.runDir = run;
    if (o.programSha256.empty() || o.programSha256 == "unknown") o.programSha256 = kTestProgramSha256;  // MG-4369 (the default is "unknown")
    o.clock = [this] { return tick(); };
    waiting = false;
    o.print = [this](const std::string& l) {
        if (l.find("\"waiting\"") != std::string::npos) waiting = true;
        if (l.find("\"resumed\"") != std::string::npos) waiting = false;
        {
            std::lock_guard<std::mutex> lock(m);
            printed.push_back(l);
        }
        if (onPrint) onPrint(l);
    };
    return runFactory(arm, cells, "pool-sha",
                      [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> { return std::unique_ptr<Route>(new PlantedRoute(*this)); }, o);
}

SendOutcome failed(FailureKind k, const std::string& code, const std::string& message) {
    SendOutcome o;
    o.response.failure = makeFailure(k, code, message);
    return o;
}
bool ended(const Result<RunResult>& r, const std::string& state, const std::string& code, int exit) {
    if (r.ok() && r.value().state == state && r.value().code == code && r.value().exitCode == exit) return true;
    std::printf("  ended as %s %s: %s\n", r.ok() ? r.value().state.c_str() : "error", r.ok() ? r.value().code.c_str() : r.error().code.c_str(),
                r.ok() ? r.value().message.c_str() : r.error().message.c_str());
    return false;
}

// ---- User Story 1: the run goes on after the reset ----
void resets(const fs::path& root) {
    {  // one song sent, weekly 100%, three polls, then low: the other two songs are sent once, in order
        Rig r(root, "weekly", 3);
        Json during;
        std::string watched;
        bool goesOn = false;
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 4) {  // the first poll: how the folder reads while the run waits
                during = readJson(r.run / "status.json");
                // The planted clock runs far ahead of the runner's real heartbeat thread, so the heartbeat is planted too.
                (void)heartbeatRunnerLock(r.run, r.clock, readJson(r.run / "runner.lock")["owner"].asString());
                const auto now = watchOnce(r.run, r.clock, 60, 0);  // ten minutes without a send, far past this stall limit
                goesOn = !now.value().ended && !now.value().stalled;
                watched = now.value().text;
                Liveness gone;
                gone.alive = [](long long, const std::string&) { return false; };
                const auto dead = watchOnce(r.run, r.clock, 60, 0, false, gone);
                check(dead.value().ended && dead.value().exitCode == 4, "when the waiting runner is gone the watch ends as paused");
                bool asked = false;
                const Json items = attention(r.run, r.clock).value();
                for (const auto& i : items["items"].asArray()) asked = asked || i["kind"].asString() == "usage";
                check(!asked, "the needs-a-person list asks for no typed reading during a wait");
            }
            return call >= 3 && call <= 5 ? r.reading(100) : r.reading(call < 3 ? 99 : 3);
        };
        const auto res = r.wait();
        check(ended(res, "done", "", 0) && r.sent == std::vector<int>({1, 2, 3}) && res.value().sends == 3, "weekly reset: every song sent exactly once");
        check(during["state"].asString() == "paused" && during["code"].asString() == "cli.usage.weekly_full" &&
                  during["waiting"]["weekly_percent"].asDouble() == 100 && during["waiting"]["polls"].asInt() == 0 &&
                  during["waiting"]["until"].asInt() - during["waiting"]["since"].asInt() == 168 * 3600 &&
                  during["waiting"]["next_poll_at"].asInt() - during["waiting"]["since"].asInt() == 600,
              "while waiting the status is paused, cli.usage.weekly_full, with the wait's times and figures");
        check(goesOn && watched.find("waiting for the usage reset") != std::string::npos, "the watch goes on during a wait, no stall");
        const std::string ev = r.events();
        check(countOf(ev, "\treset_wait\t") == 1 && countOf(ev, "\treset_poll\t") == 3 && countOf(ev, "\treset_resume\t") == 1 &&
                  ev.find("before: five_hour=10.0 weekly=100.0 after: five_hour=10.0 weekly=3.0") != std::string::npos &&
                  ev.find("cli.usage.weekly_stop") == std::string::npos && ev.find("\tstop\t") == std::string::npos,
              "one wait, three logged polls, one boundary; never stopped");
        const auto at = [&](const std::string& s) { return ev.find(s); };
        check(at("start\t1") < at("reset_wait") && at("reset_wait") < at("reset_resume") && at("reset_resume") < at("start\t2"),
              "the boundary lies between the last send before and the first send after");
        // readings: before and after song 1, the gate's reading at the limit, then the polls (calls 4..6)
        check(r.readAt.size() > 5 && r.readAt[3] - r.readAt[2] >= 600 && r.readAt[4] - r.readAt[3] >= 600 && r.readAt[5] - r.readAt[4] >= 600,
              "polls are at least ten minutes apart, the first one ten minutes after the wait began");
        check(!readJson(r.run / "status.json").contains("waiting"), "the final status holds no wait");
        check(r.printed.size() == 5 && countOf(r.printed[1], "\"waiting\"") == 1 && countOf(r.printed[2], "\"resumed\"") == 1,
              "the wait and the resume are announced");
    }
    {  // five-hour limit; the weekly limit is reached while waiting; both must drop
        Rig r(root, "both", 1);
        std::vector<std::string> codes;
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call > 1 && call < 5) codes.push_back(readJson(r.run / "status.json")["code"].asString());
            if (call == 1) return r.reading(50, 95);
            if (call == 2) return r.reading(100, 95);
            if (call == 3) return r.reading(100, 0);
            return r.reading(0, 0);
        };
        check(ended(r.wait(), "done", "", 0) && r.sent.size() == 1, "five-hour, then weekly, then both reset: sent once");
        check(codes == std::vector<std::string>({"cli.usage.five_hour_pause", "cli.usage.weekly_full", "cli.usage.weekly_full"}),
              "the code follows the limit that is still reached");
    }
    {  // a weekly-only report, and the limit reached again after the resume: a second wait
        Rig r(root, "again", 1);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            UsageReading u = r.reading(call == 1 || call == 3 ? 100 : 5, 0);
            u.fiveHourReported = false;
            return u;
        };
        check(ended(r.wait(), "done", "", 0) && r.sent.size() == 1 && countOf(r.events(), "\treset_wait\t") == 2 &&
                  countOf(r.events(), "\treset_resume\t") == 2 && r.events().find("five_hour=not_reported") != std::string::npos,
              "the limit reached again right after a resume begins a second wait");
    }
    {  // Claude Code refuses song 1 at the limit: it stays refused, the wait begins, only song 2 is sent afterwards
        Rig r(root, "refused", 2);
        r.answer = [&, good = r.answer](int cell) {
            return cell == 1 ? failed(FailureKind::SpendLimit, "cli.usage_limit", "the subscription usage limit was reached") : good(cell);
        };
        r.figures = [&](int call) -> std::optional<UsageReading> { return r.reading(call == 1 ? 99 : call == 2 ? 100 : 1); };
        const auto res = r.wait();
        check(r.sent == std::vector<int>({1, 2}) && r.record(1)["state"].asString() == "refused" && r.attempts() == 2 &&
                  countOf(r.events(), "\treset_resume\t") == 1 && res.ok() && res.value().state != "stopped",
              "a song refused at the limit is never sent again; the others follow after the reset");
    }
    {  // the same refusal without a reached limit in the reading, and a credit refusal at the limit: stopped as before
        Rig a(root, "refused_low", 2), b(root, "credit", 2);
        a.answer = [](int) { return failed(FailureKind::SpendLimit, "cli.usage_limit", "limit"); };
        a.figures = [&](int) -> std::optional<UsageReading> { return a.reading(40); };
        b.answer = [](int) { return failed(FailureKind::SpendLimit, "http.400", "your credit balance is too low"); };
        b.figures = [&](int call) -> std::optional<UsageReading> { return b.reading(call == 1 ? 99 : 100); };
        const auto stopped = a.wait();
        check(ended(stopped, "stopped", "factory.spend_refusal", 5) && a.sent.size() == 1, "a limit refusal the reading does not confirm stops the run");
        check(stopped.ok() && stopped.value().message.find("did not say clearly which one") != std::string::npos &&
                  stopped.value().message.find("Wait until the usage limit resets") != std::string::npos &&
                  stopped.value().message.find("Songs that were not sent yet go on with factory run after that.") != std::string::npos &&
                  stopped.value().message.find("factory rerun") == std::string::npos, "and the message says why and how to go on");
        check(ended(b.wait(), "stopped", "factory.spend_refusal", 5) && b.sent.size() == 1, "a credit refusal stops the run, limit or not");
    }
    {  // MG-5006: a wrong login or an unknown failure is nothing to wait for, not even when the limit is reached as well
        for (const auto& [code, runCode] : std::vector<std::pair<std::string, std::string>>{{"cli.api_key_source", "factory.api_key_source"},
                                            {"cli.isolation_void", "factory.isolation_void"}, {"cli.not_known_here", "factory.unknown_failure"}}) {
            Rig r(root, "fault_" + code, 2);
            r.answer = [&, c = code](int) { return failed(FailureKind::PolicyRefused, c, "planted reason"); };
            r.figures = [&](int call) -> std::optional<UsageReading> { return r.reading(call == 1 ? 99 : call < 4 ? 100 : 1); };
            check(ended(r.wait(), "stopped", runCode, 5) && r.sent == std::vector<int>{1} && countOf(r.events(), "\treset_wait\t") == 0,
                  "MG-5006: " + code + " stops the batch without a wait");
        }
    }
    {  // MG-3929: a rejected window counts as reached, whatever the figure says; it waits until neither is rejected
        Rig r(root, "rejected", 2);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            UsageReading u = r.reading(40);
            u.weeklyRejected = call == 2;
            u.fiveHourRejected = call == 3;
            return u;
        };
        check(ended(r.wait(), "done", "", 0), "a rejected weekly and five-hour window: the run waits, then goes on");
        check(r.sent == std::vector<int>{1, 2} && countOf(r.events(), "\treset_wait\t") == 1, "one wait, every song sent once");
    }
    {  // FR-015: Claude Code names the five-hour limit without a weekly figure: "unknown" everywhere, never 0%, and never a send
        Rig r(root, "weekly_unknown", 2);
        Json seen;
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 5) seen = readJson(r.run / "status.json");  // after a poll that still holds the rejection
            UsageReading u = r.reading(call == 1 || call > 5 ? 40 : 0);
            if (call > 1 && call < 6) {
                u.fiveHourPercent = 0;
                u.fiveHourReported = u.weeklyReported = false;
                u.fiveHourRejected = call != 5;  // call 5: no figure and no rejection is no reading at all
            }
            return u;
        };
        check(ended(r.wait(), "done", "", 0) && r.sent == std::vector<int>({1, 2}) && r.readAt.size() > 5 && countOf(r.events(), "\treset_wait\t") == 1,
              "an unknown weekly figure: the run waits, and goes on only after a reading with figures");
        check(seen["waiting"]["weekly_percent"].isNull() && seen["waiting"]["five_hour_percent"].isNull() && seen["waiting"]["figures_missing"].asInt(-1) == 0,
              "the status shows no weekly figure: " + seen["waiting"].dump());
        check(r.events().find("weekly=unknown") != std::string::npos && r.events().find("weekly=0") == std::string::npos, "the events say unknown: " + r.events());
        const Json after = r.record(1)["budget"]["usage_after"];
        check(after["weekly_percent"].isNull() && after["weekly_reported"].isBool() && !after["weekly_reported"].asBool(true), "the record too: " + after.dump());
    }
    {  // MG-3929: extra usage during the wait stops the run, also when the figures are low
        Rig r(root, "overage", 2);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            UsageReading u = r.reading(call == 2 || call == 3 ? 100 : 3);
            u.usingOverage = call == 4;
            return u;
        };
        check(ended(r.wait(), "stopped", "cli.usage.extra_usage", 5), "extra usage during the wait: stopped");
        check(r.sent == std::vector<int>{1} && r.readAt.size() == 4, "nothing more is sent or read");
    }
    for (const int from : {1, 4}) {  // MG-4198: a note that cannot be read is named, before the first song and during the wait
        Rig r(root, "overage_note" + std::to_string(from), 2);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            UsageReading u = r.reading(call == 2 || call == 3 ? 100 : 3);
            u.usingOverage = call >= from;
            if (u.usingOverage) u.extraUsageNote = "the note X cannot be read";
            return u;
        };
        const auto res = r.wait();
        check(ended(res, "stopped", "cli.usage.extra_usage", 5), "an unreadable extra-usage note stops the run");
        check(res.ok() && res.value().message.find("the note X cannot be read") != std::string::npos, "and the stop names it");
        check(r.sent.size() == (from == 1 ? 0u : 1u), "nothing more is sent");
    }
    {  // MG-4047: Claude Code names the session or the weekly limit: the wait begins as for the older wording
        for (const char* code : {"cli.session_limit", "cli.weekly_limit"}) {
            Rig r(root, std::string("named-") + code, 2);
            r.answer = [&](int cell) {
                if (cell == 1) return failed(FailureKind::SpendLimit, code, "You've hit your limit");
                SendOutcome o;
                o.response.ok = true;
                o.response.text = "x";
                return o;
            };
            r.figures = [&](int call) -> std::optional<UsageReading> { return r.reading(call == 2 ? 100 : 3); };
            const auto res = r.wait();
            check(res.ok() && res.value().state == "incomplete" && r.sent == std::vector<int>{1, 2} && countOf(r.events(), "\treset_resume\t") == 1,
                  std::string("the wait begins after ") + code);
            check(r.record(1)["state"].asString() == "refused", "the refused song stays refused");
        }
    }
    {  // MG-4047: a known reset time from an earlier start: with the flag the run waits for it and reads no usage before it
        Rig r(root, "known_reset", 2);
        r.answer = [&, good = r.answer](int cell) {
            if (cell != 1 || r.attempts() > 1) return good(cell);
            SendOutcome o = failed(FailureKind::RateLimited, "cli.session_limit", "You've hit your session limit");
            o.limit = Json(JsonObject{{"kind", Json("session")}, {"source", Json("event")}, {"resets_at", Json(r.clock + 7200)}});
            return o;
        };
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(3); };
        check(ended(r.wait([](RunOptions& o) { o.waitForReset = false; }), "paused", "factory.session_limit", 4), "without the flag: paused");
        const std::int64_t reset = r.record(1)["limit"]["resets_at"].asInt();
        const std::size_t before = r.readAt.size();
        const auto res = r.wait();
        check(res.ok() && res.value().state == "incomplete" && r.sent == std::vector<int>{1, 2}, "with the flag: song 2 follows after the reset");
        check(r.readAt.size() > before && r.readAt[before] >= reset, "no usage reading before the known reset");
    }
    {  // two jobs and a cell cap: the cap counts over the whole command
        Rig r(root, "cap", 6, 0.5);  // MG-5323: planned, so that songs go side by side from the start
        std::atomic<bool> waited{false};
        r.figures = [&](int) -> std::optional<UsageReading> {
            // MG-4573: 99% before the limit, so one song uses about 1 point and the songs after the reset (20%) fit
            if (r.attempts() < 2 || waited) return r.reading(waited ? 20 : 99);
            if (r.events().find("reset_wait") != std::string::npos) waited = true;  // the first poll is still at the limit
            return r.reading(100);
        };
        const auto res = r.wait([](RunOptions& o) { o.jobs = 2; o.capCells = 4; });
        auto numbers = r.sent;
        std::sort(numbers.begin(), numbers.end());
        check(ended(res, "paused", "factory.cap", 4) && res.value().sends == 4 && r.attempts() == 4 && waited &&
                  std::adjacent_find(numbers.begin(), numbers.end()) == numbers.end(),
              "two jobs, cap 4: four different songs over the whole command");
    }
}

// ---- User Story 2: waiting costs and risks nothing ----
void safeWaiting(const fs::path& root) {
    {  // a refusal of the reader ends the polling
        Rig r(root, "bad_model_reply", 2);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 1) return r.reading(100);
            UsageReading u;
            u.failureNote = "it looks like a model reply (cli.usage.reader_model_reply_suspected)";
            u.neverAskAgain = true;
            return u;
        };
        const auto res = r.wait([](RunOptions& o) { o.resetMaxWaitSeconds = 3600; });  // a wrong program that asks on ends soon
        check(ended(res, "paused", "factory.usage_unknown", 4) && r.readAt.size() == 2 && r.sent.empty() && r.attempts() == 0,
              "a suspected model reply: one poll, no second try, paused, nothing sent");
        check(res.ok() && res.value().message.find("no further usage reading is made") != std::string::npos &&
                  res.value().message.find("cli.usage.reader_model_reply_suspected") != std::string::npos,
              "the message says that the polling stopped, and why");
        check(countOf(r.events(), "\treset_poll\t0\t0\tpaused\tno_reading") == 1 && !readJson(r.run / "status.json").contains("waiting"),
              "the failed poll is logged; the wait is over");
    }
    for (const std::string kind : {"failed", "nothing", "throws"}) {  // missing figures: still paused, asked again
        Rig r(root, "missing_" + kind, 2);
        Json seen;
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 1) return r.reading(100);
            if (call > 4) return r.reading(1);
            if (call == 4) seen = readJson(r.run / "status.json");  // after two polls without figures
            if (kind == "nothing") return std::nullopt;
            if (kind == "throws") throw 1;
            UsageReading u;
            u.failureNote = "planted: no figures";
            return u;
        };
        const auto res = r.wait();
        check(ended(res, "done", "", 0) && r.sent == std::vector<int>({1, 2}), kind + ": the run goes on when the figures are back");
        check(countOf(r.events(), "\treset_poll\t0\t0\tpaused\tno_reading") == 3 && countOf(r.events(), "\treset_resume\t") == 1,
              kind + ": three polls without figures, one boundary");
        check(r.readAt.size() > 4 && r.readAt[2] - r.readAt[1] >= 600 && r.readAt[3] - r.readAt[2] >= 600 && r.readAt[4] - r.readAt[3] >= 600,
              kind + ": asked again only one interval later");
        check(seen["state"].asString() == "paused" && seen["code"].asString() == "factory.usage_unknown" &&
                  seen["waiting"]["figures_missing"].asInt() == 2 && seen["waiting"]["weekly_percent"].isNull() &&
                  seen["waiting"]["five_hour_percent"].isNull() &&
                  (kind != "failed" || seen["message"].asString().find("planted: no figures") != std::string::npos),
              kind + ": the status says that the figures are missing, never 0%");
    }
    // The reader names the time of its next read (cli.usage.folder_limit): the run asks once, then, not one interval later.
    for (const std::int64_t interval : {std::int64_t{300}, std::int64_t{7200}})
        for (const bool atStart : {true, false}) {
            const std::string name = std::string(atStart ? "named_start_" : "named_poll_") + std::to_string(interval);
            Rig r(root, name, 2);
            std::int64_t due = 0;
            std::size_t sentBefore = 9;
            const int first = atStart ? 1 : 2;  // the reading without figures: before the first song, or at the first poll
            r.figures = [&](int call) -> std::optional<UsageReading> {
                if (call < first) return r.reading(100);
                if (call > first) {
                    if (call == first + 1) sentBefore = r.sent.size();
                    return r.reading(1);
                }
                UsageReading u;
                u.failureNote = "planted (cli.usage.folder_limit)";
                due = u.askAgainAt = r.clock + 1800;
                return u;
            };
            const auto res = r.wait([&](RunOptions& o) { o.resetPollSeconds = interval; });
            check(ended(res, "done", "", 0) && r.sent == std::vector<int>({1, 2}) && sentBefore == 0, name + ": nothing sent before the figures are back");
            const auto next = static_cast<std::size_t>(first);  // the reading after it
            check(r.readAt.size() > next && r.readAt[next] >= due && r.readAt[next] <= due + 100, name + ": asked again once, at the time the reader named");
        }
    {  // no figures at all until the longest wait
        Rig r(root, "missing_always", 1);
        r.figures = [](int) { return std::optional<UsageReading>(); };
        check(ended(r.wait([](RunOptions& o) { o.resetMaxWaitSeconds = 7200; }), "paused", "factory.reset_wait_expired", 4) && r.sent.empty() &&
                  r.readAt.size() > 5,
              "figures missing from the start: the run waits to the longest wait and sends nothing");
    }
    {  // the last song: nothing is left to wait for
        Rig r(root, "missing_last", 1);
        r.figures = [&](int call) { return call == 1 ? std::optional<UsageReading>(r.reading(20)) : std::optional<UsageReading>(); };
        check(ended(r.wait(), "paused", "factory.usage_unsettled", 4) && r.events().find("reset_wait") == std::string::npos,
              "no wait after the last song");
    }
    {  // earlier cells: 1 uncertain (interrupted), 2 failed; only 3 and 4 are unsent
        Rig r(root, "earlier", 4);
        writeFile(r.run / "cells" / "001" / "attempt-1" / "record.json", R"({"schema":"mg.factory.attempt/1","state":"sending","started_at":1799990000})");
        writeFile(r.run / "cells" / "002" / "attempt-1" / "record.json", R"({"schema":"mg.factory.attempt/1","state":"failed","started_at":1799990000})");
        writeFile(r.run / "events.log", "2027-01-15T05:13:20Z\tstart\t1\t1\tsending\t\n2027-01-15T05:13:20Z\tstart\t2\t1\tsending\t\n");  // MG-4833
        r.figures = [&](int call) -> std::optional<UsageReading> { return r.reading(call < 4 ? 100 : 1); };
        const auto res = r.wait();
        check(ended(res, "incomplete", "factory.uncertain", 3) && r.sent == std::vector<int>({3, 4}) && r.attempts() == 4,
              "after a wait an uncertain and a failed song are not sent again");
    }
    {  // a quiet window: the poll waits until it is over
        Rig r(root, "quiet", 1);
        const fs::path quiet = root / "quiet_dir";
        fs::create_directories(quiet);
        const std::int64_t over = kStart + 5000;
        r.onClock = [&](std::int64_t t) {
            std::error_code ec;
            if (t > over) fs::remove(quiet / "QUIET", ec);
        };
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 1) writeFile(quiet / "QUIET", "x");
            return r.reading(call == 1 ? 100 : 1);
        };
        check(ended(r.wait([&](RunOptions& o) { o.quietDir = quiet; o.quietPollMs = 1; }), "done", "", 0) && r.readAt[1] > over,
              "no usage reading starts during a quiet window");
    }
    for (const std::string code : {"cli.usage_limit", "cli.weekly_limit"}) {
        // refused at the limit and no figures right after it: the run waits; the refused song is not sent again
        Rig r(root, "unsettled_" + code.substr(4), 4);
        r.answer = [&](int n) {
            if (n == 1) return failed(FailureKind::SpendLimit, code, "limit");
            SendOutcome o;
            o.response.ok = true;
            o.response.text = "x";
            return o;
        };
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 2 || call == 3) return std::nullopt;
            return r.reading(call == 1 ? 99 : 1);
        };
        const auto res = r.wait();
        check(res.ok() && r.sent == std::vector<int>({1, 2, 3, 4}) && countOf(r.events(), "\treset_resume\t") == 1 &&
                  r.record(1)["state"].asString() == "refused" && !r.record(1)["budget"]["settled"].asBool(true),
              "a limit refusal without figures after it: the run waits and goes on with the other songs: " + code);
    }
    {  // MG-4858 (ruling 376): two jobs, no figures after either; song 2 is refused without a named window: one wait, and the run goes on
        Rig r(root, "unsettled_unnamed_pair", 4, 0.5);  // MG-5323: planned, so that songs go side by side from the start
        r.answer = [good = r.answer](int cell) { return cell == 2 ? failed(FailureKind::SpendLimit, "cli.usage_limit", "limit") : good(cell); };
        std::atomic<int> after{0};
        r.figures = [&](int) -> std::optional<UsageReading> {
            if (r.attempts() < 2) return r.reading(20);
            return after++ < 2 ? std::optional<UsageReading>() : r.reading(1);
        };
        const auto res = r.wait([](RunOptions& o) { o.jobs = 2; });
        auto numbers = r.sent;
        std::sort(numbers.begin(), numbers.end());
        check(res.ok() && res.value().state != "stopped" && countOf(r.events(), "\treset_wait\t") == 1 && numbers == std::vector<int>({1, 2, 3, 4}) &&
                  r.record(2)["state"].asString() == "refused",
              "an unnamed refusal beside a wait for figures: still one wait, every song sent once");
    }
    {  // the same with a refusal of the reader: the run ends
        Rig r(root, "unsettled_refused", 4);
        r.answer = [](int) { return failed(FailureKind::SpendLimit, "cli.usage_limit", "limit"); };
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 1) return r.reading(99);
            UsageReading u;
            u.neverAskAgain = true;
            return u;
        };
        check(ended(r.wait(), "stopped", "factory.spend_refusal", 5) && r.sent.size() == 1 && r.events().find("reset_wait") == std::string::npos,
              "a limit refusal and a refusal of the reader stop the run; no wait begins");
    }
    {  // two jobs: song 2 reaches the limit while song 1 has no figures after it
        Rig r(root, "unsettled_pair", 4, 0.5);  // MG-5323: planned, so that songs go side by side from the start
        std::atomic<int> after{0};
        r.figures = [&](int) -> std::optional<UsageReading> {
            if (r.attempts() < 2) return r.reading(20);
            const int n = after++;
            return n == 0 ? std::optional<UsageReading>() : r.reading(n == 1 ? 100 : 1);
        };
        const auto res = r.wait([](RunOptions& o) { o.jobs = 2; });
        auto numbers = r.sent;
        std::sort(numbers.begin(), numbers.end());
        check(res.ok() && r.events().find("reset_wait") != std::string::npos && numbers == std::vector<int>({1, 2, 3, 4}),
              "missing figures beside a reached limit: one wait, every song sent once");
    }
}

// ---- User Story 3: consent and plan after the wait ----
void approvals(const fs::path& root) {
    {  // the wait outlasts the 24-hour consent
        Rig r(root, "stale", 2);
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(r.clock > kStart + 90000 ? 1 : 100); };
        check(ended(r.wait(), "paused", "consent.stale", 4) && r.sent.empty(), "a consent past its age: paused, nothing sent");
        check(!r.printed.empty() && r.printed[0].find("The consent holds until") != std::string::npos,
              "the first message says until when the consent holds");
        check(r.readAt.back() <= kStart + 86400 + 60, "MG-4672: no usage reading after the consent ran out");
    }
    // MG-4672: a usage reading starts Claude Code, so it needs the approval too, and is asked for it right before each start.
    for (const std::string how : {"taken back", "gone", "between two tries"}) {
        Rig r(root, "no_reading_" + how, 2);
        const fs::path store = root / ("consents " + how) / "consent-store.json";
        check(writeConsent(r.run, r.planSha, r.clock, kTestProgramSha256, store).ok(), "consent recorded");
        const auto takeBack = [&] {
            if (how == "gone") fs::remove(r.run / "consent.json");
            else check(ws::ConsentStoreFile(store).withdraw(ws::Withdrawal::all("studio")).stored.ok(), "the consents are taken back");
        };
        int starts = 0;
        r.figures = [&](int call) -> std::optional<UsageReading> {
            ++starts;
            if (call == 3) takeBack();
            if (call == 3 && how == "between two tries") {  // as the reader of the command line: a failed try, a wait, the next try
                if (!UsageConsent::refusal()) ++starts;
                return std::nullopt;
            }
            return r.reading(100);
        };
        const auto res = r.wait([&](RunOptions& o) {
            o.consentStore = store;
            o.resetMaxWaitSeconds = 7200;
        });
        check(ended(res, "paused", "consent.stale", 4) && r.sent.empty() && starts == 3 && countOf(r.events(), "\tconsent_stale\t") == 1,
              "MG-4672: the approval " + how + " while the run waits: no further reading, paused (" + std::to_string(starts) + " starts)");
        check(res.ok() && res.value().message.find("the consent no longer covers") != std::string::npos, "MG-4672: an existing message says why");
    }
    for (const bool full : {false, true}) {  // after a song: it is paid and keeps its record; the reading after it isn't started
        Rig r(root, full ? "after_song_full" : "after_song", 2);
        int fullReadings = 0;
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(10); };
        const auto plain = r.answer;
        r.answer = [&](int cell) {
            if (cell == 1) fs::remove(r.run / "consent.json");
            return plain(cell);
        };
        const auto options = [&](RunOptions& o) {
            o.waitForReset = !full;
            if (full) o.usageFull = [&](std::int64_t) -> std::optional<UsageReading> {
                ++fullReadings;
                return r.reading(10);
            };
        };
        check(ended(r.wait(options), "paused", "consent.stale", 4) && r.sent == std::vector<int>({1}) && r.readAt.size() == 1 && fullReadings == 0,
              "MG-4672: the approval is gone when a song comes back: no reading after it, paused (" + std::to_string(r.readAt.size()) + ", " +
                  std::to_string(fullReadings) + ")");
        const Json rec = r.record(1);
        check(rec["state"].asString() == "replied" && rec["reply_sha256"].isString() && !rec["budget"]["settled"].asBool(true),
              "MG-4672: the song that was paid keeps its record: " + rec["state"].asString());
        r.approve();
        check(ended(r.wait(options), "done", "", 0) && r.sent == std::vector<int>({1, 2}) && r.attempts() == 2,
              "MG-4672: approved again, the run goes on with the song that wasn't sent, and sends nothing twice");
    }
    {  // before a song: the first reading has no five-hour figure, and the approval goes while it is read
        Rig r(root, "before_full", 1);
        int fullReadings = 0;
        r.figures = [&](int) -> std::optional<UsageReading> {
            fs::remove(r.run / "consent.json");
            UsageReading u = r.reading(10);
            u.fiveHourReported = false;
            return u;
        };
        const auto res = r.wait([&](RunOptions& o) {
            o.waitForReset = false;
            o.usageFull = [&](std::int64_t) -> std::optional<UsageReading> {
                ++fullReadings;
                return r.reading(10);
            };
        });
        check(ended(res, "paused", "consent.stale", 4) && r.sent.empty() && fullReadings == 0, "MG-4672: the second reading before a song asks too");
    }
    {  // the same wait, but the person approves the same plan again during it
        Rig r(root, "renewed", 1);
        const std::string first = sha256Hex(readFile(r.run / "consent.json"));
        bool renewed = false;
        r.figures = [&](int) -> std::optional<UsageReading> {
            if (r.clock > kStart + 80000 && !renewed) {
                renewed = true;
                r.approve();
            }
            return r.reading(r.clock > kStart + 90000 ? 1 : 100);
        };
        check(ended(r.wait(), "done", "", 0) && r.sent.size() == 1, "a renewed consent: the run goes on");
        const std::string receipt = r.record(1)["consent_receipt_id"].asString();
        check(receipt == "consent:" + sha256Hex(readFile(r.run / "consent.json")) && receipt != "consent:" + first,
              "the attempt names the consent it was sent under");
    }
    for (const bool removed : {false, true}) {
        Rig r(root, removed ? "plan_gone" : "plan_changed", 1);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 2) {
                Json pin = readJson(r.run / "run.json");
                pin["purpose"] = Json("smoke");
                if (removed) fs::remove(r.run / "run.json");
                else writeFile(r.run / "run.json", pin.dump());
            }
            return r.reading(call == 1 ? 100 : 1);
        };
        check(ended(r.wait(), "paused", "factory.plan_changed", 4) && r.sent.empty(),
              std::string(removed ? "a removed" : "a changed") + " plan: paused, nothing sent");
    }
}

// ---- User Story 4: ending a wait; the flag off ----
void endings(const fs::path& root) {
    for (const std::string flag : {"STOP", "PAUSE"}) {
        Rig r(root, "flag_" + flag, 1);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 2) (void)setFlag(r.run, flag, true);
            return r.reading(call == 1 ? 100 : 1);  // even when the reset is seen in the same look
        };
        const bool stop = flag == "STOP";
        check(ended(r.wait(), stop ? "stopped" : "paused", stop ? "factory.stop_file" : "factory.pause_file", stop ? 5 : 4) && r.sent.empty() &&
                  r.events().find("reset_resume") == std::string::npos,
              flag + " ends the wait, nothing sent");
    }
    // MG-4562: set after the wait has taken its own last look: when the run says that it goes on, or while the usage is read again
    // before the next song (reading 3). Nothing is booked, nothing is sent.
    for (const std::string when : {"going-on", "next-reading"})
        for (const std::string why : {"STOP", "PAUSE", "consent", "offline"}) {
            Rig r(root, "after_wait_" + when + "_" + why, 1);
            const auto set = [&] {
                if (why == "offline") r.offline = true;
                else if (why == "consent") fs::remove(r.run / "consent.json");
                else (void)setFlag(r.run, why, true);
            };
            r.onPrint = [&](const std::string& line) {
                if (when == "going-on" && line.find("\"resumed\"") != std::string::npos) set();
            };
            r.figures = [&](int call) -> std::optional<UsageReading> {
                if (when == "next-reading" && call == 3) set();
                return r.reading(call == 1 ? 100 : 1);
            };
            const auto res = r.wait();
            const std::string code = why == "STOP" ? "factory.stop_file" : why == "PAUSE" ? "factory.pause_file" : why == "consent" ? "consent.stale" : "net.offline";
            check(ended(res, why == "STOP" ? "stopped" : "paused", code, why == "STOP" ? 5 : 4) && r.sent.empty() && r.attempts() == 0 &&
                      countOf(r.events(), "\treset_resume\t") == 1 && static_cast<int>(r.readAt.size()) == (when == "going-on" ? 2 : 3),
                  "MG-4562: " + why + " after the wait (" + when + "): nothing booked or sent (" + (res.ok() ? res.value().code : std::string("error")) + ", sent " +
                      std::to_string(r.sent.size()) + ", readings " + std::to_string(r.readAt.size()) + ")");
        }
    {
        Rig r(root, "expired", 1);
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(100); };
        const auto res = r.wait([](RunOptions& o) { o.resetMaxWaitSeconds = 3600; });
        check(ended(res, "paused", "factory.reset_wait_expired", 4) && r.sent.empty() && r.readAt.size() <= 7, "the longest wait ends the run paused");
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(1); };
        check(ended(r.wait(), "done", "", 0) && r.sent.size() == 1, "the same command goes on after the reset");
    }
    {  // another runner takes the folder: its status stays, this runner sends nothing
        Rig r(root, "takeover", 1);
        r.figures = [&](int call) -> std::optional<UsageReading> {
            if (call == 2) {
                Json lock = readJson(r.run / "runner.lock");
                lock["owner"] = Json("another");
                writeFile(r.run / "runner.lock", lock.dump());
                writeFile(r.run / "status.json", R"({"state":"running","code":"theirs"})");
            }
            return r.reading(100);
        };
        check(ended(r.wait(), "stopped", "factory.runner_superseded", 5) && r.sent.empty() &&
                  readJson(r.run / "status.json")["code"].asString() == "theirs",
              "a takeover ends the wait and leaves the new runner's status alone");
    }
    {  // the flag off: exactly as before
        Rig w(root, "off_weekly", 1), f(root, "off_five", 1);
        const auto off = [](RunOptions& o) { o.waitForReset = false; };
        w.figures = [&](int) -> std::optional<UsageReading> { return w.reading(100); };
        f.figures = [&](int) -> std::optional<UsageReading> { return f.reading(20, 95); };
        check(ended(w.wait(off), "stopped", "cli.usage.weekly_stop", 5) && w.readAt.size() == 1, "without the flag weekly 100% stops the run");
        check(ended(f.wait(off), "paused", "cli.usage.five_hour_pause", 4) && f.readAt.size() == 1, "without the flag the five-hour limit pauses the run");
        check((w.events() + f.events()).find("reset_") == std::string::npos && w.printed.empty(), "without the flag nothing new is written or printed");
    }
}

// MG-4810: eight songs go at once. The limit halts the run after the first answer, and then one of the others turns out not to
// have left: the message is about the songs that did leave. [planted: the number put in at the halt -> 8]
void countedWhenAllEnded(const fs::path& root) {
    Rig r(root, "eight", 9, 0.5);  // MG-5323: planned, so that songs go side by side from the start
    r.step = 1;  // eight jobs look at the same time
    std::atomic<bool> full{false};
    std::atomic<int> going{0};
    r.figures = [&](int) -> std::optional<UsageReading> { return full ? r.reading(20, 96) : r.reading(20, 10); };
    r.answer = [&](int cell) {
        ++going;
        const auto until = [](const std::function<bool()>& ready) {
            for (int i = 0; i < 2000 && !ready(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        };
        SendOutcome o;
        o.response.ok = true;
        o.response.text = "x";
        if (cell == 8) {
            until([&] { return going == 8; });
            full = true;
            return o;
        }
        until([&] { return full.load(); });
        std::this_thread::sleep_for(std::chrono::milliseconds(500));  // the halt comes first
        if (cell != 1) return o;
        SendOutcome no = failed(FailureKind::InvalidRequest, "cli.prompt_too_long", "refused before it left");  // MG-5006: a code that no rule names would stop the run
        no.reachedModel = false;
        return no;
    };
    const auto res = r.wait([](RunOptions& o) {
        o.waitForReset = false;
        o.jobs = 8;
    });
    check(ended(res, "paused", "cli.usage.five_hour_pause", 4) && r.sent.size() == 8, "eight songs at once, then the limit");
    const std::string stored = readFile(r.run / "status.json");
    check(res.ok() && res.value().message.find("no further song was sent; 7 were sent before") != std::string::npos &&
              stored.find("7 were sent before") != std::string::npos,
          "the song that did not leave isn't counted: " + (res.ok() ? res.value().message : res.error().message) + "\n" + stored);
}

// ---- MG-4573 amendment 001, item 4: a song that waits for one of the run's own songs sees a STOP or PAUSE file at once, not when that
// song has ended. The file is taken away again before song 1 ends, so only a look during the wait can have seen it.
void ownWaitSeesTheFiles(const fs::path& root) {
    for (const std::string mark : {"STOP", "PAUSE"}) {
        Rig r(root, "own_wait_" + mark, 2, 4);
        r.figures = [&](int) -> std::optional<UsageReading> { return r.reading(50, 88); };  // 88 + 4 fits under 95, 88 + 4 x 2 does not
        std::atomic<bool> waits{false};
        r.onPrint = [&](const std::string& line) {
            if (line.find("waits for one of them to end") == std::string::npos) return;
            if (!waits) writeFile(r.run / mark, "x");
            waits = true;
        };
        const auto plain = r.answer;
        r.answer = [&](int cell) {
            if (cell == 1) {
                for (int i = 0; i < 1500 && !waits; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
                std::this_thread::sleep_for(std::chrono::milliseconds(3000));
                std::error_code ec;
                fs::remove(r.run / mark, ec);
            }
            return plain(cell);
        };
        const auto res = r.wait([](RunOptions& o) {
            o.waitForReset = false;
            o.jobs = 2;
            o.quietPollMs = 5;
        });
        const std::string state = mark == "STOP" ? "stopped" : "paused", code = mark == "STOP" ? "factory.stop_file" : "factory.pause_file";
        check(waits, mark + ": the second song waited for the first");
        check(res.ok() && res.value().state == state && res.value().code == code && r.sent == std::vector<int>({1}),
              mark + " file while a song waits for an own song: " + (res.ok() ? res.value().state + " " + res.value().code : res.error().message) + ", " +
                  std::to_string(r.sent.size()) + " sent");
    }
}
}  // namespace

MG_TEST_MAIN(factory_reset_wait_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_reset_wait_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    resets(root);
    safeWaiting(root);
    approvals(root);
    endings(root);
    countedWhenAllEnded(root);
    ownWaitSeesTheFiles(root);
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_reset_wait_check: OK\n");
    return failures == 0 ? 0 : 1;
}
