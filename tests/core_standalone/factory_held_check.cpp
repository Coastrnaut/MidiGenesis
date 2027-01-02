// MG-5245 (Qt-free): the song runner while another program holds its files, and while another runner takes its folder. A planted route
// (no program, no model, no connection) counts the sends of every song; the clock is planted, the holds are real.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "held_file.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;
using mg::test::HeldFile;
using mg::test::kHoldsBlock;
using mg::test::Shares;
using Clock = std::chrono::steady_clock;

const std::int64_t kT0 = 1800000000;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}
void put(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

struct Drill;
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Drill& d) : d_(d) {}
    SendOutcome send(const StructuredRequest& req, const fs::path& dir) override;

private:
    Drill& d_;
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Drill& d) : d_(d) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override;
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::optional<Error> sendHold() const override;
    std::unique_ptr<RouteSender> makeSender() override;

private:
    Drill& d_;
};

// One run folder. during(n) runs while song n is with Claude; sends and start times outlive a second Start.
struct Drill {
    fs::path run;
    Arm arm;
    std::vector<Cell> cells;
    std::atomic<std::int64_t> clock{kT0};
    std::atomic<std::int64_t> steady{500};
    std::function<void()> resolved;  // the run's files are checked, its lock isn't taken yet
    std::function<void(int)> during;
    std::function<void(int)> booked;  // song n is with the route, its program not yet started; once per song
    std::set<int> wasBooked;
    std::atomic<bool> offline{false};
    std::atomic<int> usagePercent{-1};  // -1: a route without a usage reading and an approval
    Json caps;  // the cost cap, part of the plan that is approved
    std::function<void(RunOptions&)> more;
    std::vector<std::string> waiting;
    std::mutex m;
    std::map<int, int> sends;
    std::map<int, Clock::time_point> began;
    std::vector<std::string> printed;
    std::map<std::string, int> numberByText;
    std::vector<std::unique_ptr<HeldFile>> holds;

    Drill(const fs::path& root, const std::string& name, int songs) : run(root / name) {
        put(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
        arm = parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
        for (int i = 1; i <= songs; ++i) {
            cells.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
            numberByText[cellRequestText(cells.back()).value()] = i;
        }
    }
    RunResult go(int jobs = 1, int heartbeatSeconds = 30, std::shared_ptr<RunControl> control = nullptr) {
        RunOptions o;
        o.runDir = run;
        o.jobs = jobs;
        o.heartbeatSeconds = heartbeatSeconds;
        o.control = std::move(control);
        o.caps = caps;
        o.programSha256 = std::string(64, 'e');  // the approval names it (MG-4369: "unknown" never matches)
        o.clock = [this] { return clock.load(); };
        o.steadyClock = [this] { return steady.load(); };
        o.onWaiting = [this](const std::string& text) {
            std::lock_guard<std::mutex> lock(m);
            waiting.push_back(text);
        };
        o.print = [this](const std::string& line) {
            std::lock_guard<std::mutex> lock(m);
            printed.push_back(line);
        };
        const auto route = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            if (resolved) resolved();
            return std::unique_ptr<Route>(new PlantedRoute(*this));
        };
        if (usagePercent >= 0) {
            o.usage = [this]() -> std::optional<UsageReading> { return UsageReading{double(usagePercent), 10, clock, "reader"}; };
            if (!fs::exists(run / "consent.json")) {
                o.dryRun = true;
                const auto plan = runFactory(arm, cells, "pool-sha", route, o);
                check(plan.ok() && writeConsent(run, plan.value().planSha256, clock, o.programSha256).ok(), run.filename().string() + ": plan and approval");
                o.dryRun = false;
            }
        }
        if (more) more(o);
        auto r = runFactory(arm, cells, "pool-sha", route, o);
        if (r.ok()) return r.value();
        RunResult refused;
        refused.state = "refused";
        refused.code = r.error().code;
        refused.message = r.error().message;
        return refused;
    }
    void hold(const fs::path& file, Shares shares, std::chrono::milliseconds howLong) {
        auto h = std::make_unique<HeldFile>(file, shares, howLong);
        check(h->held(), run.filename().string() + ": the test could not hold " + file.filename().string());
        std::lock_guard<std::mutex> lock(m);
        holds.push_back(std::move(h));
    }
    Clock::time_point freeFrom() {
        std::lock_guard<std::mutex> lock(m);
        return holds.back()->until();
    }
    void holdsOver() {
        for (auto& h : holds) h->wait();
    }
    fs::path lock() const { return run / "runner.lock"; }
    fs::path record(int n) const { return attemptFolder(run, n, 1) / "record.json"; }
    std::string state(int n) const {
        auto j = Json::parse(get(record(n)));
        return j.ok() ? j.value()["state"].asString() : "no record";
    }
    bool costsNothing(int n) const {
        auto j = Json::parse(get(record(n)));
        return j.ok() && j.value()["cost_usd_eq"].isNumber() && j.value()["cost_usd_eq"].asDouble() == 0;
    }
    bool eachOnce() {
        for (const auto& c : cells)
            if (sends[c.number] != 1) return false;
        return true;
    }
    int sent(int song) {
        std::lock_guard<std::mutex> lock(m);
        return sends[song];
    }
    bool waitFor(const std::function<bool()>& what, std::chrono::seconds limit = 8s) {
        const auto end = Clock::now() + limit;
        while (!what() && Clock::now() < end) std::this_thread::sleep_for(5ms);
        return what();
    }
    int allSends() {
        int n = 0;
        for (const auto& [song, count] : sends) n += count;
        return n;
    }
    bool saidOnce(const std::string& what) {
        int n = 0;
        for (const auto& line : printed) n += has(line, what);
        return n == 1;
    }
};

bool PlantedRoute::usesSubscriptionGuard() const { return d_.usagePercent >= 0; }
std::optional<Error> PlantedRoute::sendHold() const {
    return d_.offline ? std::optional<Error>(Error{"net.offline", "Offline is on"}) : std::nullopt;
}
std::unique_ptr<RouteSender> PlantedRoute::makeSender() { return std::make_unique<PlantedSender>(d_); }

SendOutcome PlantedSender::send(const StructuredRequest& req, const fs::path&) {
    const int n = d_.numberByText.at(req.turns.front().text);
    bool first = false;
    {
        std::lock_guard<std::mutex> lock(d_.m);
        first = d_.wasBooked.insert(n).second;
    }
    if (first && d_.booked) d_.booked(n);
    std::optional<Error> told;  // Offline and the last look, as the Claude Code route right before its program starts
    if (d_.offline) told = Error{"net.offline", "Offline is on"};
    else if (lastLook) told = lastLook();
    if (told) {
        SendOutcome refused;
        refused.response.failure = makeFailure(FailureKind::PolicyRefused, told->code, told->message);
        refused.reachedModel = false;
        return refused;
    }
    {
        std::lock_guard<std::mutex> lock(d_.m);
        ++d_.sends[n];
        d_.began[n] = Clock::now();
    }
    if (d_.during) d_.during(n);
    SendOutcome o;
    o.response.ok = true;
    o.response.text = "SONG \"x\"\n";
    o.response.isMock = true;
    return o;
}

std::string told(const RunResult& r) { return " (" + r.state + ", " + r.code + ", " + r.message + ")"; }

// Another runner takes the folder at the planted time. "" when it was refused.
std::string takeAs(const fs::path& run, std::int64_t now) {
    static const long long self = platform::currentProcessId();
    std::string owner;
    const Liveness living{[](long long pid, const std::string&) { return pid == self; }, "other-host"};
    return takeRunnerLock(run, now, living, &owner).ok() ? owner : std::string();
}

}  // namespace

// MG-4858 with MG-4833: a start line counts as a sent song, except after a whole line which says that nothing was started.
void takenBackStart(const fs::path& root) {
    const fs::path run = root / "taken_back";
    fs::create_directories(run / "cells");
    const std::string start = "2027-01-15T08:00:00Z\tstart\t3\t1\tsending\t\n", back = "2027-01-15T08:00:01Z\tend\t3\t1\tpending\tcli.usage.weekly_stop\n";
    const auto last = [&](const std::string& log) {
        std::ofstream(run / "events.log", std::ios::binary | std::ios::trunc) << log;
        const AttemptsSeen seen = attemptsSeen(run, 3);
        return seen.sure ? seen.last : -1;
    };
    check(last(start) == 1, "MG-4858: a start line alone counts as a sent song");
    check(last(start + back) == 0, "MG-4858: taken back, the song was not sent");
    check(last(start + back + start) == 1, "MG-4858: started again, it counts again");
    check(last(start + back.substr(0, back.find("ding\t"))) == 1, "MG-4858: a line cut off inside the word takes nothing back");
    check(last(start + "2027-01-15T08:00:01Z\tend\t3\t1\trefused\tcli.usage.weekly_stop\n") == 1, "MG-4858: every other end keeps the start");
    check(last(start + "2027-01-15T08:00:01Z\tend\t4\t1\tpending\tcli.usage.five_hour_pause\n") == 1, "MG-4858: the line of another song takes nothing back");
}

MG_TEST_MAIN(factory_held_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_held_" + std::to_string(platform::currentProcessId()));
    fs::remove_all(root);
    fs::create_directories(root);
    takenBackStart(root);

    for (const auto howLong : {500ms, 2000ms}) {
        const std::string ms = std::to_string(howLong.count());
        {   // H1: the record is held when the finished song is written into it
            Drill d(root, "record" + ms, 3);
            d.during = [&](int n) { d.hold(d.record(n), Shares::Everything, howLong); };
            const RunResult r = d.go();
            check(r.state == "done" && d.eachOnce(), "H1 record held " + ms + " ms: the batch goes on, each song sent once" + told(r));
        }
        {   // H2: the lock is held while it is renewed (every second here)
            Drill d(root, "lock" + ms, 2);
            d.during = [&](int n) {
                if (n != 1) return;
                const auto before = fs::last_write_time(d.lock());
                const auto giveUp = Clock::now() + 10s;
                while (fs::last_write_time(d.lock()) == before && Clock::now() < giveUp) std::this_thread::sleep_for(5ms);
                std::this_thread::sleep_for(700ms);  // the next renewal comes in 300 ms
                d.hold(d.lock(), Shares::ReadWrite, howLong);
                std::this_thread::sleep_for(howLong + 1500ms);
            };
            const RunResult r = d.go(1, 1);
            check(r.state == "done" && d.eachOnce(), "H2 lock held " + ms + " ms: the batch goes on" + told(r));
            check(!has(get(d.run / "events.log"), "superseded"), "H2 lock held " + ms + " ms: nobody speaks of another runner");
        }
        {   // H3: nobody can read the lock when the next song is due
            Drill d(root, "unreadable" + ms, 2);
            d.during = [&](int n) {
                if (n == 1) d.hold(d.lock(), Shares::Nothing, howLong);
            };
            const RunResult r = d.go();
            check(r.state == "done" && d.eachOnce(), "H3 lock unreadable " + ms + " ms: the batch goes on" + told(r));
            if (kHoldsBlock && d.sends[2] == 1) check(d.began[2] >= d.freeFrom(), "H3: no song starts before the lock could be read");
        }
    }
    {   // H4: the log is held
        Drill d(root, "log", 1);
        d.during = [&](int) { d.hold(d.run / "events.log", Shares::Nothing, 500ms); };
        const RunResult r = d.go();
        check(r.state == "done" && has(get(d.run / "events.log"), "\tend\t1\t1\t"), "H4 the log is held: no line is lost" + told(r));
    }
    {   // E1: the lock is held when the run ends
        Drill d(root, "end", 1);
        d.during = [&](int) { d.hold(d.lock(), Shares::ReadWrite, 1000ms); };
        const RunResult r = d.go();
        d.holdsOver();
        check(r.state == "done" && !fs::exists(d.lock()), "E1 the runner's lock is gone after the run" + told(r));
    }

    if constexpr (kHoldsBlock) {  // L1: the record is held for too long; the next Start finds the paid song
        Drill d(root, "long-record", 3);
        d.during = [&](int n) {
            if (n == 1 && d.allSends() == 1) d.hold(d.record(1), Shares::ReadWrite, 5000ms);
        };
        const RunResult r = d.go();
        check(r.state == "stopped" && r.code == "io.rename" && d.allSends() == 1, "L1 the batch stops after song 1" + told(r));
        check(has(r.message, d.record(1).string()) && has(r.message, "another program has it open"), "L1 the text names the record" + told(r));
        check(has(r.message, "answer is saved"), "L1 the text says that the answer is safe" + told(r));
        d.holdsOver();
        const RunResult again = d.go();
        check(again.state == "done" && d.eachOnce(), "L1 the next Start keeps song 1 and sends only the others" + told(again));
    }
    for (const bool damaged : {false, true}) {  // L2: the lock can't be renewed for more than 120 s of the planted clock
        if (!damaged && !kHoldsBlock) continue;
        const std::string name = damaged ? "L2 damaged lock" : "L2 held lock";
        Drill d(root, damaged ? "long-damaged" : "long-lock", 3);
        d.during = [&](int n) {
            if (n == 1) {
                check(d.waitFor([&] { return d.sent(2) == 1; }), name + ": both songs are under way");
                if (damaged) put(d.lock(), "{");
                else d.hold(d.lock(), Shares::ReadWrite, 16000ms);
                d.clock += 95;  // no renewal for 95 s: no further song
            } else if (n == 2) {
                std::this_thread::sleep_for(9s);
                d.clock += 130;  // and now for longer than a takeover needs
                std::this_thread::sleep_for(1s);
            }
        };
        const RunResult r = d.go(2);
        check(r.state == "stopped" && r.code == "factory.lock_held" && r.exitCode == 5, name + ": the run ends for that reason" + told(r));
        check(d.sends[3] == 0 && d.allSends() == 2, name + ": no song starts after 90 s without a renewal");
        check(d.state(2) == "replied", name + ": the song under way is saved, not " + d.state(2));
        check(has(r.message, d.lock().string()) && !has(r.message, "another runner") &&
                  has(r.message, damaged ? " is damaged and could not be read for " : " could not be renewed for ") && has(r.message, "because another program has it open") != damaged,
              name + ": the text names the lock file and the reason" + told(r));
        const auto words = r.message.find(" seconds");
        const auto figure = words == std::string::npos ? std::string::npos : r.message.find_last_not_of("0123456789", words - 1);
        const int seconds = figure == std::string::npos ? 0 : std::atoi(r.message.c_str() + figure + 1);
        check(seconds >= 225 && seconds < 240, name + ": the text counts from the last renewal" + told(r));
        check(has(r.message, damaged ? "delete the file" : "when the file is free"), name + ": the text says what to do" + told(r));
        check(d.saidOnce("No song starts until"), name + ": one line tells what the run waits for");
    }

    for (const bool hidden : {false, true}) {  // T1, T2: a real takeover between two songs; T2: a hold hides it for a moment
        const std::string name = hidden ? "T2 hidden takeover" : "T1 takeover";
        Drill d(root, hidden ? "takeover-hidden" : "takeover", 3);
        std::string other;
        d.during = [&](int n) {
            if (n != 1 || !other.empty()) return;
            d.clock += 121;
            other = takeAs(d.run, d.clock);
            if (hidden) d.hold(d.lock(), Shares::Nothing, 1500ms);
        };
        const RunResult r = d.go();
        d.holdsOver();
        check(!other.empty() && r.code == "factory.runner_superseded" && r.exitCode == 5 && d.allSends() == 1, name + ": no further song" + told(r));
        check(has(get(d.lock()), other), name + ": the other runner's lock stays");
        releaseRunnerLock(d.run, other);
        const RunResult second = d.go();
        check(second.state == "done" && d.eachOnce(), name + ": both runners together send each song once" + told(second));
    }
    {   // T3: a late renewal and a takeover at the same moment: the claim decides
        const fs::path run = root / "claim";
        fs::create_directories(run);
        const std::string mine = takeAs(run, kT0);
        const std::string before = get(run / "runner.lock");
        fs::create_directory(run / "runner.lock.claim");  // another program is just taking the lock
        check(heartbeatRunnerLock(run, kT0 + 30, mine).ok(), "T3 a renewal in time needs no claim");
        put(run / "runner.lock", before);
        check(!heartbeatRunnerLock(run, kT0 + 100, mine).ok() && get(run / "runner.lock") == before, "T3 a late renewal gives way to a takeover");
        fs::remove(run / "runner.lock.claim");
        check(heartbeatRunnerLock(run, kT0 + 100, mine).ok() && !fs::exists(run / "runner.lock.claim"), "T3 a late renewal works alone and leaves no claim");
    }
    {   // M0: another runner has made the attempt already, whatever the lock says
        Drill d(root, "made", 3);
        d.during = [&](int n) {
            if (n == 1) put((fs::create_directories(d.record(2).parent_path()), d.record(2)), R"({"state":"sending","cell":2,"attempt":1})");
        };
        const RunResult r = d.go();
        check(d.sent(2) == 0 && d.sent(3) == 1, "M0 a song that another runner has started isn't sent; the next one is" + told(r));
        check(has(get(d.run / "events.log"), "\tsong_taken\t2\t") && d.saidOnce("cell 2: this song has already been started, by another runner or by an earlier run"), "M0 it is logged and said");
    }
    {   // M1: the first runner's name comes back into the lock after the second one has started the next song
        Drill d(root, "name-back", 3);
        d.during = [&](int n) {
            if (n != 1) return;
            const std::string mine = get(d.lock());
            d.clock += 121;
            check(!takeAs(d.run, d.clock).empty(), "M1 the second runner takes the folder");
            put((fs::create_directories(d.record(2).parent_path()), d.record(2)), R"({"state":"sending","cell":2,"attempt":1})");
            put(d.lock(), mine);
        };
        const RunResult r = d.go();
        check(d.sent(1) == 1 && d.sent(2) == 0, "M1 the song of the second runner isn't sent again" + told(r));
    }
    {   // M2 (a guard): a takeover after the booking and before the program starts
        Drill d(root, "booked", 2);
        std::string other;
        d.booked = [&](int) {
            d.clock += 121;
            other = takeAs(d.run, d.clock);
        };
        const RunResult r = d.go();
        check(!other.empty() && d.allSends() == 0 && r.code == "factory.runner_superseded", "M2 the booked song isn't started" + told(r));
        check(has(get(d.lock()), other), "M2 the other runner's lock stays");
    }
    if constexpr (kHoldsBlock)  // M3: a booked song finds the lock unreadable; meanwhile the person or another song decides otherwise
        for (const std::string what : {"nothing", "offline", "stop", "usage", "other-song"}) {
            Drill d(root, "last-look-" + what, 2);
            const int jobs = what == "other-song" ? 2 : 1;
            if (what == "usage") d.usagePercent = 10;
            auto control = std::make_shared<RunControl>();
            std::thread person;
            std::atomic<bool> holding{false};
            d.booked = [&](int n) {
                if (n != jobs) return;  // song 1, or song 2 while song 1 is under way
                if (jobs == 2) d.waitFor([&] { return d.sent(1) == 1; });
                d.hold(d.lock(), Shares::Nothing, 1500ms);
                holding = true;
                person = std::thread([&] {
                    std::this_thread::sleep_for(500ms);
                    if (what == "offline") d.offline = true;
                    if (what == "stop") control->stop = true;
                    if (what == "usage") d.usagePercent = 95;
                });
            };
            d.during = [&](int n) {
                if (what != "other-song" || n != 1) return;
                d.waitFor([&] { return holding.load(); });
                std::this_thread::sleep_for(300ms);
                fs::create_directories(d.record(1).parent_path() / "reply.txt");  // this answer can't be stored
            };
            const RunResult r = d.go(jobs, 30, control);
            if (person.joinable()) person.join();
            const std::string name = "M3 " + what;
            if (what == "nothing") {
                check(r.state == "done" && d.eachOnce() && r.sends == 2, name + ": the song starts after the hold, once" + told(r));
                check(!fs::exists(attemptFolder(d.run, 1, 2)), name + ": it stays one attempt");
            } else {
                const std::string code = what == "offline" ? "net.offline" : what == "stop" ? "factory.stop_asked"
                                         : what == "usage" ? "cli.usage.five_hour_pause" : "factory.reply_unsaved";
                check(r.code == code && d.sent(jobs) == 0, name + ": the song isn't started" + told(r));
                if (what == "offline" || what == "usage")
                    check(r.sends == 0 && d.costsNothing(1), name + ": it counts as no send and keeps no cost back: " + std::to_string(r.sends) + told(r));
            }
        }
    {   // B1: the wait of a booked song is too long; the cost cap is for two songs
        Drill d(root, "booked-long", 3);
        std::string mine;
        std::thread time;
        d.more = [](RunOptions& o) { o.caps = usdCaps("2", "1").value(); };
        d.booked = [&](int n) {
            if (n != 2) return;
            mine = get(d.lock());
            put(d.lock(), "{");
            d.clock += 95;
            time = std::thread([&] {
                std::this_thread::sleep_for(3s);
                d.clock += 130;
            });
        };
        const RunResult r = d.go();
        if (time.joinable()) time.join();
        check(r.code == "factory.lock_held" && r.exitCode == 5 && d.allSends() == 1 && r.sends == 1, "B1 the run ends, the booked song isn't sent" + told(r));
        check(d.state(2) == "refused" && has(r.message, "Song 2 was not sent.") && has(r.message, "factory rerun --cell 2"), "B1 the text says how it is sent later" + told(r));
        d.booked = nullptr;
        fs::remove(d.lock());
        const RunResult rest = d.go();
        check(d.sent(3) == 1 && d.sent(2) == 0, "B1 nothing is kept back for song 2: the cap has room for song 3" + told(rest));
        d.more = [](RunOptions& o) { o.rerunCell = 2; };
        const RunResult rerun = d.go();
        check(rerun.code == "factory.cap_usd" && d.sent(2) == 0, "B1 the cap holds for the rerun" + told(rerun));
    }
    {   // B2: two jobs; the one at the gate has waited too long and ends the run, and then the lock is free for the booked song
        Drill d(root, "ended-itself", 3);
        std::atomic<bool> damaged{false};
        d.booked = [&](int n) {
            if (n != 2) return;
            check(d.waitFor([&] { return d.sent(1) == 1; }), "B2 song 1 is under way");
            const std::string mine = get(d.lock());
            put(d.lock(), "{");
            damaged = true;
            std::this_thread::sleep_for(2s);  // song 1 ends, and its job waits at the gate
            d.clock += 125;
            std::this_thread::sleep_for(3s);
            put(d.lock(), mine);
        };
        d.during = [&](int n) {
            if (n == 1) d.waitFor([&] { return damaged.load(); });
        };
        const RunResult r = d.go(2);
        check(r.code == "factory.lock_held" && d.sent(1) == 1 && d.sent(3) == 0, "B2 the run ends itself" + told(r));
        check(d.sent(2) == 0 && r.sends == 1 && d.state(2) == "refused", "B2 the booked song doesn't start after that" + told(r));
        check(has(r.message, "Song 2 was not sent.") && has(r.message, "factory rerun --cell 2"), "B2 the text names the song" + told(r));
    }
    // MG-5323: song 1 came in full and showed no five-hour figure, so songs 2 and 3 go side by side. Song 3 is booked and then waits for the lock.
    // Meanwhile the figure comes, song 2 is still being made and nobody can tell what a song uses. The cap has room for three songs: a booking
    // that is kept leaves none for song 3.
    for (const bool waits : {false, true}) {  // true: with "wait for the reset"
        const std::string name = std::string("MG-5323 booked, use unknown") + (waits ? ", waits for the reset" : "");
        Drill d(root, waits ? "booked-unknown-waits" : "booked-unknown", 3);
        d.usagePercent = 10;
        d.caps = usdCaps("3", "1").value();
        const auto times = [&](const std::string& what) {
            const std::string log = get(d.run / "events.log");
            int n = 0;
            for (auto at = log.find(what); at != std::string::npos; at = log.find(what, at + 1)) ++n;
            return n;
        };
        std::atomic<bool> fiveHour{false};
        std::thread other;
        d.more = [&](RunOptions& o) {
            o.usage = [&]() -> std::optional<UsageReading> {
                const bool five = fiveHour;
                UsageReading u{five ? 10.0 : 0.0, 10, d.clock, "reader"};
                u.fiveHourReported = five;
                return u;
            };
            if (!waits) return;
            o.waitForReset = true;
            o.resetPollSeconds = o.resetTickMs = 1;
            o.print = [&d, say = o.print](const std::string& line) {
                say(line);
                if (has(line, "\"waiting\"")) d.clock += 2;  // the next look at the usage is due
            };
        };
        d.booked = [&](int n) {
            if (n != 3) return;
            check(d.waitFor([&] { return d.sent(2) == 1; }), name + ": song 2 is under way");
            const std::string mine = get(d.lock());
            put(d.lock(), "{");
            fiveHour = true;
            other = std::thread([&, mine] {
                check(d.waitFor([&] { return times("\tlock_wait\t3\t") == 1; }, 20s), name + ": song 3 waits for the lock");
                put(d.lock(), mine);
            });
        };
        d.during = [&](int n) {
            if (n == 2) d.waitFor([&] { return times("\tusage_headroom\t3\t") > 0 || d.sent(3) > 0; }, 20s);
        };
        auto control = std::make_shared<RunControl>();
        const RunResult r = d.go(2, 30, control);
        if (other.joinable()) other.join();
        check(times("\tusage_headroom\t3\t") == 1 && times("\tend\t3\t1\tpending\tfactory.usage_headroom_five_hour") == 1,
              name + ": song 3 is refused once and its booking given back once" + told(r));
        check(control->going == 0, name + ": no song counts as going at the end: " + std::to_string(control->going));
        if (waits) {
            check(r.state == "done" && d.eachOnce() && r.sends == 3, name + ": after the wait song 3 is sent, once" + told(r));
            check(times("\treset_wait\t") == 1, name + ": the run waited" + told(r));
            continue;
        }
        check(r.state == "paused" && r.code == "factory.usage_headroom_five_hour" && r.exitCode == 4, name + ": the run pauses" + told(r));
        check(has(r.message, "this run can't tell yet how much of your five-hour usage one song takes, and other songs are still being made; cell 3 was not started; this song was not sent; the next start of the run sends it"),
              name + ": the reason" + told(r));
        check(d.sent(3) == 0 && d.allSends() == 2 && r.sends == 2 && !fs::exists(attemptFolder(d.run, 3, 1)),
              name + ": nothing was sent for song 3, and songs 1 and 2 alone count: " + std::to_string(r.sends) + told(r));
        const RunResult rest = d.go(2);
        check(rest.state == "done" && d.eachOnce() && rest.sends == 1, name + ": the next Start sends song 3, and no other song again" + told(rest));
        const RunResult again = d.go(2);
        check(d.eachOnce() && again.sends == 0, name + ": one more Start sends nothing" + told(again));
    }
    if constexpr (kHoldsBlock) {  // N1: the log is held from the moment at which the run's files are checked: no song is left out silently
        Drill d(root, "log-at-start", 3);
        d.more = [](RunOptions& o) { o.onlyCell = 1; };
        const RunResult first = d.go();
        check(d.state(1) == "replied" && d.allSends() == 1, "N1 song 1 is made: " + d.state(1) + told(first));
        d.more = nullptr;
        d.resolved = [&] {
            const fs::path log = d.run / "events.log";
            std::ofstream(log, std::ios::binary | std::ios::app) << "2027-01-15T08:00:00Z\tresume\t0\t0\trunning\t\n";
            d.hold(log, Shares::Nothing, 60s);
        };
        const RunResult r = d.go();
        d.holds.back()->release();
        check(r.state == "refused" && has(r.message, "events.log") && d.allSends() == 1, "N1 the start is refused and names the log" + told(r));
        d.resolved = nullptr;
        const RunResult again = d.go();
        check(again.state == "done" && d.eachOnce(), "N1 the next Start makes the other songs" + told(again));
    }
    if constexpr (kHoldsBlock) {  // G1: nobody can read the log when the next songs are due
        Drill d(root, "log-unreadable", 3);
        d.during = [&](int n) {
            if (n == 1) std::this_thread::sleep_for(50ms), d.hold(d.run / "events.log", Shares::Nothing, 7000ms);
        };
        const RunResult r = d.go();
        const std::string log = get(d.run / "events.log");
        check(r.state == "done" && d.eachOnce() && !has(log, "song_taken") && !has(log, "log_lost"), "G1 the songs wait for the log and are all made" + told(r));
        check(d.began[2] >= d.freeFrom() && !d.saidOnce("has already been started"), "G1 no song starts before, and nobody blames another runner");
    }
    {   // G2: the log can't be read for longer
        Drill d(root, "log-gone", 3);
        std::thread time;
        d.during = [&](int n) {
            if (n != 1) return;
            fs::remove(d.run / "events.log");
            fs::create_directory(d.run / "events.log");
            time = std::thread([&] {
                std::this_thread::sleep_for(7s);
                d.clock += 121;
            });
        };
        const RunResult r = d.go();
        if (time.joinable()) time.join();
        check(r.code == "factory.log_unreadable" && r.exitCode == 5 && d.allSends() == 1 && has(r.message, (d.run / "events.log").string()),
              "G2 the run ends with the log's name" + told(r));
        check(d.saidOnce("It can't be told whether the next song was started before"), "G2 the wait is told once");
    }
    {   // M4, M7 (guards): two living runners in one folder, both sending
        Drill d(root, "two", 4), e(root, "two", 4);
        std::atomic<bool> firstEnded{false};
        RunResult second;
        std::string statusAfterFirst;
        std::thread other;
        e.clock = kT0 + 121;
        e.more = [](RunOptions& o) { o.liveness.host = "other-host"; };
        e.during = [&](int n) {
            if (n != 2) return;
            check(e.waitFor([&] { return firstEnded.load(); }, 15s), "M4 the first runner ends while the second one sends");
            statusAfterFirst = get(e.run / "status.json");
        };
        d.during = [&](int n) {
            if (n != 1) return;
            d.clock += 121;
            other = std::thread([&] { second = e.go(); });
            check(d.waitFor([&] { return e.sent(2) == 1; }, 15s), "M4 the second runner sends the next song");
        };
        const RunResult r = d.go();
        firstEnded = true;
        if (other.joinable()) other.join();
        check(r.code == "factory.runner_superseded", "M4 the first runner says that it lost the folder" + told(r));
        for (int n = 1; n <= 4; ++n) check(d.sent(n) + e.sent(n) == 1, "M4 song " + std::to_string(n) + " is sent once by both together" + told(second));
        check(has(statusAfterFirst, "running"), "M7 the status stays the second runner's: " + statusAfterFirst);
    }
    if constexpr (kHoldsBlock) {  // M7: the removal at the end waits for a hold, and meanwhile the lock gets another owner
        const fs::path run = root / "release";
        fs::create_directories(run);
        const std::string mine = takeAs(run, kT0);
        const std::string theirs = R"({"pid":1,"host":"other-host","heartbeat_at":1800000200,"owner":"somebody else","epoch":2})";
        {
            HeldFile held(run / "runner.lock", Shares::ReadWrite, 1000ms);
            std::thread ends([&] { releaseRunnerLock(run, mine); });
            std::this_thread::sleep_for(300ms);
            put(run / "runner.lock", theirs);
            ends.join();
        }
        check(get(run / "runner.lock") == theirs, "M7 another runner's lock isn't removed");
    }
    {   // M6: a reservation left behind by a runner that has ended; the clock set back while the lock can't be renewed
        const fs::path run = root / "left";
        fs::create_directories(run);
        const std::string mine = takeAs(run, kT0);
        fs::create_directory(run / "runner.lock.claim");
        const Status s = heartbeatRunnerLock(run, kT0 + 100, mine);
        check(!s.ok() && s.error().code == "factory.lock_claimed", "M6 a late renewal says that the lock is reserved: " + (s.ok() ? "ok" : s.error().code));
        fs::last_write_time(run / "runner.lock.claim", fs::file_time_type::clock::now() - 200s);
        check(heartbeatRunnerLock(run, kT0 + 100, mine).ok() && !fs::exists(run / "runner.lock.claim"), "M6 an old reservation is taken away");

        Drill d(root, "clock-back", 3);
        d.during = [&](int n) {
            if (n == 1) {
                check(d.waitFor([&] { return d.sent(2) == 1; }), "M6 both songs are under way");
                put(d.lock(), "{");
                d.clock -= 3600;
                d.steady += 95;
            } else if (n == 2) {
                std::this_thread::sleep_for(3s);
                d.steady += 130;
                std::this_thread::sleep_for(1s);
            }
        };
        const RunResult r = d.go(2);
        check(r.code == "factory.lock_held" && d.sent(3) == 0, "M6 the clock set back: no song without a renewal, and an end" + told(r));
    }
    if constexpr (kHoldsBlock) {  // W1: a longer wait is told once, and its end too
        Drill d(root, "told", 2);
        d.during = [&](int n) {
            if (n != 1) return;
            d.hold(d.lock(), Shares::ReadWrite, 8000ms);
            d.clock += 95;
        };
        const RunResult r = d.go();
        check(r.state == "done" && d.eachOnce() && d.saidOnce("No song starts until"), "W1 the wait is told once" + told(r));
        check(d.waiting.size() == 2 && has(d.waiting[0], d.lock().string()) && d.waiting[1].empty(), "W1 the window hears of the wait and of its end");
    }
    if constexpr (kHoldsBlock) {  // C1: the approval can't be read
        Drill d(root, "approval", 2);
        d.usagePercent = 10;
        d.during = [&](int n) {
            if (n == 1) d.hold(d.run / "consent.json", Shares::Nothing, 5000ms);
        };
        const RunResult r = d.go();
        check(r.state == "paused" && r.code == "consent.unreadable" && d.allSends() == 1 && has(r.message, "consent.json") &&
                  has(r.message, "another program has it open") && !has(r.message, "approve"),
              "C1 a held approval: a true text" + told(r));
        d.holdsOver();
        const RunResult again = d.go();
        check(again.state == "done" && d.eachOnce(), "C1 the next Start goes on without a new approval" + told(again));
    }
    if constexpr (kHoldsBlock) {  // C2: the approval is held when a booked song is about to start, and free again soon after
        Drill d(root, "approval-booked", 2);
        d.usagePercent = 10;
        d.booked = [&](int n) {
            if (n == 1) d.hold(d.run / "consent.json", Shares::Nothing, 3500ms);
        };
        const RunResult r = d.go();
        check(r.state == "paused" && r.code == "consent.unreadable" && d.allSends() == 0 && r.sends == 0 && has(r.message, "another program has it open"),
              "C2 a held approval ends the run with the true reason" + told(r));
        check(has(r.message, "Song 1 was not sent.") && has(r.message, "factory rerun --cell 1"), "C2 the text names the song" + told(r));
    }
    if constexpr (kHoldsBlock) {  // M8: a hold while the run waits for the usage reset
        Drill d(root, "reset", 2);
        d.usagePercent = 95;
        std::atomic<int> readings{0};
        d.more = [&](RunOptions& o) {
            o.waitForReset = true;
            o.resetPollSeconds = 60;
            o.resetTickMs = 5;
            o.clock = [&] { return d.clock += 2; };  // so that the time for the next reading comes
            o.usage = [&, usage = o.usage] {
                if (++readings == 1) {
                    auto r = usage();
                    d.hold(d.lock(), Shares::Nothing, 800ms);
                    d.usagePercent = 10;
                    return r;
                }
                return usage();
            };
        };
        const RunResult r = d.go();
        check(r.state == "done" && d.eachOnce(), "M8 the wait for the reset outlasts a hold" + told(r));
    }
    {   // T4: somebody deleted the lock
        Drill d(root, "gone", 2);
        d.during = [&](int) { fs::remove(d.lock()); };
        const RunResult r = d.go();
        check(r.code == "factory.runner_lost" && r.exitCode == 5 && d.allSends() == 1 && has(r.message, "runner.lock is gone") &&
                  !has(r.message, "another runner"),
              "T4 the lock is gone: no further song, and a true text" + told(r));
    }
    for (int i = 0; i < 5; ++i) {  // T5: the hold ends, and both runners want the folder at once; the last hold outlasts a try to renew (2.5 s), by far, for slow computers
        const std::string name = "T5 race " + std::to_string(i);
        Drill d(root, "wait" + std::to_string(i), 3);
        std::string other;
        std::thread second;
        d.during = [&](int n) {
            if (n != 1 || second.joinable()) return;
            d.hold(d.lock(), Shares::ReadWrite, i < 4 ? 800ms : 15000ms);
            d.clock += 125;
            second = std::thread([&] {
                std::this_thread::sleep_until(d.freeFrom() - 20ms);
                for (int k = 0; k < 40 && other.empty(); ++k) {
                    other = takeAs(d.run, d.clock);
                    std::this_thread::sleep_for(5ms);
                }
            });
        };
        const RunResult r = d.go();
        if (second.joinable()) second.join();
        // Then the run ends itself, and the second runner can only come after it. On a busy computer a short hold can do the same.
        const bool endedItself = r.code == "factory.lock_held";
        if (endedItself)
            check(r.state == "stopped" && has(r.message, "runner.lock could not be renewed for 125 seconds, because another program has it open.") &&
                      r.sends == 1 && d.allSends() == 1 && d.state(1) == "replied" && !fs::exists(attemptFolder(d.run, 1, 2)) &&
                      d.state(2) == "no record" && d.state(3) == "no record",
                  name + ": the run ended itself with the true reason; song 1 was booked and sent once, the others not at all" + told(r));
        else
            check(i < 4 || !kHoldsBlock, name + ": the long hold ends the run" + told(r));
        if (other.empty() && !endedItself) {
            check(r.state == "done" && d.eachOnce(), name + ": the first runner kept the folder and made every song" + told(r));
        } else if (r.state != "done") {
            check(endedItself || (r.code == "factory.runner_superseded" && d.allSends() == 1), name + ": the first runner lost the folder and sent nothing more" + told(r));
            d.holdsOver();
            if (!other.empty()) releaseRunnerLock(d.run, other);
            const RunResult rest = d.go();
            check(rest.state == "done" && d.eachOnce(), name + ": each song once" + told(rest));
        } else {
            check(d.eachOnce(), name + ": the second runner came after the end; each song once");
            releaseRunnerLock(d.run, other);
        }
    }
    {   // T6: the computer slept for ten minutes and nobody took the folder
        Drill d(root, "standby", 2);
        std::int64_t renewed = 0;
        d.during = [&](int n) {
            if (n == 1) d.clock += 600;
            else renewed = Json::parse(get(d.lock())).value()["heartbeat_at"].asInt();
        };
        const RunResult r = d.go();
        check(r.state == "done" && d.eachOnce() && renewed == kT0 + 600, "T6 after standby the lock is renewed before the next song" + told(r));
    }
    if constexpr (kHoldsBlock) {  // F1: the next try after a failed renewal comes after 5 s, not after the usual pause
        Drill d(root, "next-try", 1);
        double after = -1;
        d.during = [&](int) {
            const auto renewed = [&, last = fs::last_write_time(d.lock())] {
                std::error_code ec;
                const auto now = fs::last_write_time(d.lock(), ec);
                return !ec && now != last;
            };
            std::this_thread::sleep_for(8s);
            d.hold(d.lock(), Shares::ReadWrite, 5000ms);  // the first renewal, at 10 s, fails at about 12.5 s
            d.holds.back()->wait();
            check(d.waitFor(renewed, 20s), "F1 the lock is renewed again");
            after = std::chrono::duration<double>(Clock::now() - d.freeFrom()).count();
        };
        const RunResult r = d.go(1, 10);
        check(r.state == "done" && after >= 0 && after < 6.5, "F1 the next try comes within 5 s: " + std::to_string(after) + " s after the hold" + told(r));
    }
    if constexpr (kHoldsBlock) {  // T7: Stop is obeyed while a song waits for the lock
        Drill d(root, "stop", 2);
        auto control = std::make_shared<RunControl>();
        std::thread person;
        Clock::time_point asked;
        d.during = [&](int n) {
            if (n != 1) return;
            d.hold(d.lock(), Shares::ReadWrite, 12000ms);
            d.clock += 95;
            person = std::thread([&] {
                std::this_thread::sleep_for(1s);
                asked = Clock::now();
                control->stop = true;
            });
        };
        const RunResult r = d.go(1, 30, control);
        check(r.code == "factory.stop_asked" && d.allSends() == 1, "T7 Stop ends the wait for the lock" + told(r));
        if (person.joinable()) person.join();
        check(Clock::now() - asked < 3s + 2500ms, "T7 Stop is obeyed at once, not when the hold ends");  // 2.5 s: the lock's removal at the end
    }

    fs::remove_all(root);
    if (failures == 0) std::printf("factory_held_check: OK\n");
    return failures == 0 ? 0 : 1;
}
