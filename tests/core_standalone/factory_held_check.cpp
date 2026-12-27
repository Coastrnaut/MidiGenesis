// MG-5245 (Qt-free): the song runner while another program holds its files, and while another runner takes its folder. A planted route
// (no program, no model, no connection) counts the sends of every song; the clock is planted, the holds are real.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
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
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<PlantedSender>(d_); }

private:
    Drill& d_;
};

// One run folder. during(n) runs while song n is with Claude; sends and start times outlive a second Start.
struct Drill {
    fs::path run;
    Arm arm;
    std::vector<Cell> cells;
    std::atomic<std::int64_t> clock{kT0};
    std::function<void(int)> during;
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
        o.clock = [this] { return clock.load(); };
        o.print = [this](const std::string& line) {
            std::lock_guard<std::mutex> lock(m);
            printed.push_back(line);
        };
        auto r = runFactory(arm, cells, "pool-sha", [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(*this));
        }, o);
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
    bool eachOnce() {
        for (const auto& c : cells)
            if (sends[c.number] != 1) return false;
        return true;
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

SendOutcome PlantedSender::send(const StructuredRequest& req, const fs::path&) {
    const int n = d_.numberByText.at(req.turns.front().text);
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

MG_TEST_MAIN(factory_held_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_held_" + std::to_string(platform::currentProcessId()));
    fs::remove_all(root);
    fs::create_directories(root);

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

    if (kHoldsBlock) {  // L1: the record is held for too long; the next Start finds the paid song
        Drill d(root, "long-record", 3);
        d.during = [&](int n) {
            if (n == 1 && d.allSends() == 1) d.hold(d.record(1), Shares::ReadWrite, 5000ms);
        };
        const RunResult r = d.go();
        check(r.state == "stopped" && r.code == "io.rename" && d.allSends() == 1, "L1 the batch stops after song 1" + told(r));
        check(has(r.message, d.record(1).string()) && has(r.message, "another program has it open"), "L1 the text names the record" + told(r));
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
                  has(r.message, damaged ? "can't be read" : "another program has it open"),
              name + ": the text names the lock file and the reason" + told(r));
        check(d.saidOnce("no song starts until"), name + ": one line tells what the run waits for");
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
    {   // T4: somebody deleted the lock
        Drill d(root, "gone", 2);
        d.during = [&](int) { fs::remove(d.lock()); };
        const RunResult r = d.go();
        check(r.code == "factory.runner_lost" && r.exitCode == 5 && d.allSends() == 1 && has(r.message, "runner.lock is gone") &&
                  !has(r.message, "another runner"),
              "T4 the lock is gone: no further song, and a true text" + told(r));
    }
    for (int i = 0; i < 4; ++i) {  // T5: the hold ends, and both runners want the folder at once
        const std::string name = "T5 race " + std::to_string(i);
        Drill d(root, "wait" + std::to_string(i), 3);
        std::string other;
        std::thread second;
        d.during = [&](int n) {
            if (n != 1 || second.joinable()) return;
            d.hold(d.lock(), Shares::ReadWrite, 1500ms);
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
        if (other.empty()) {
            check(r.state == "done" && d.eachOnce(), name + ": the first runner kept the folder and made every song" + told(r));
        } else if (r.state != "done") {
            check(r.code == "factory.runner_superseded" && d.allSends() == 1, name + ": the first runner lost the folder and sent nothing more" + told(r));
            releaseRunnerLock(d.run, other);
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
    if (kHoldsBlock) {  // T7: Stop is obeyed while a song waits for the lock
        Drill d(root, "stop", 2);
        auto control = std::make_shared<RunControl>();
        std::thread person;
        d.during = [&](int n) {
            if (n != 1) return;
            d.hold(d.lock(), Shares::ReadWrite, 8000ms);
            d.clock += 95;
            person = std::thread([&] {
                std::this_thread::sleep_for(1s);
                control->stop = true;
            });
        };
        const RunResult r = d.go(1, 30, control);
        check(r.code == "factory.stop_asked" && d.allSends() == 1, "T7 Stop ends the wait for the lock" + told(r));
        if (person.joinable()) person.join();
    }

    fs::remove_all(root);
    if (failures == 0) std::printf("factory_held_check: OK\n");
    return failures == 0 ? 0 : 1;
}
