// MG-5323 core.factory_first_song_alone (Qt-free): while nobody can tell how much of the five-hour usage one song takes, a batch makes one
// song at a time, with the default number of songs at once. A stand-in route and stand-in readings: no program is started, nothing is sent.
// Each song says through a signal that the other side did its part; a limit of 30 s only ends a broken run, and then the case is red.
// Red on the code before MG-5323: every case that names "alone" or "no full reading" (a second song starts beside the first; a song is sent
// without a figure). "no-five-hour-figure" is red without ruling 531 (songs side by side from the start). The cases "side by side" are green there too and guard the way back. "all-at-once" is red while a waiting job looks at
// the number of songs going: the job whose song has ended takes the next song at once, and the number is the same again.
#include "mg_test_main.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        ++failures;
    }
}
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

const std::string kProgram(64, 'e');

std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
int countOf(const std::string& text, const std::string& part) {
    int n = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}
SendOutcome good() {
    SendOutcome o;
    o.response.ok = true;
    o.response.text = "SONG \"x\"\nEND OF SONG\n";
    o.response.isMock = true;
    return o;
}
SendOutcome bad(FailureKind kind, const std::string& code) {
    SendOutcome o;
    o.response.failure = makeFailure(kind, code, "planted");
    return o;
}
std::string only(int cell) {
    return "Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell " + std::to_string(cell) +
           " waits until that song has ended.";
}
std::string several(int cell, int going) {
    return "No further song starts for now: this run can't tell yet how much of your five-hour usage one song takes. Cell " + std::to_string(cell) + " waits until the " +
           std::to_string(going) + " songs that are being made have ended.";
}

const std::string kNoFigure = "your usage report shows no five-hour figure, so this run can't tell whether another song still fits";

struct Rig {
    std::string name;
    fs::path run;
    Arm arm;
    int songs;
    RunOptions o;
    std::atomic<std::int64_t> t{1800000000};
    std::atomic<bool> frozen{false}, late{false};
    std::atomic<int> sends{0}, inFlight{0}, peak{0}, reads{0};
    std::atomic<double> level{10};
    std::function<SendOutcome(int cell)> answer = [](int) { return good(); };
    std::function<UsageReading(int k)> figures;  // the k-th reading; unset: the level
    std::map<std::string, int> numbers;
    std::mutex m;
    std::string lines, shown;  // printed; and the text that the studio shows now
    bool cleared = false;

    Rig(const fs::path& root, const std::string& caseName, int n, std::optional<double> planned = std::nullopt) : name(caseName), run(root / caseName), songs(n) {
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock-model")}, {"mock", Json("mock.json")}});
        if (planned) j["usage_points_per_song"] = Json(*planned);
        arm = parseArm(j, root).value();
        o.runDir = run;
        o.programSha256 = kProgram;
        o.clock = [this] { return frozen ? t.load() : ++t; };
        o.usage = [this]() -> std::optional<UsageReading> {
            const int k = ++reads;
            return figures ? figures(k) : now();
        };
        o.print = [this](const std::string& l) {
            std::lock_guard<std::mutex> lock(m);
            lines += l + "\n";
        };
        o.onWaiting = [this](const std::string& l) {
            std::lock_guard<std::mutex> lock(m);
            shown = l;
            if (l.empty()) cleared = true;
        };
    }
    UsageReading now() { return UsageReading{level.load(), 20.0, o.clock(), "planted"}; }
    UsageReading weeklyOnly(bool shared) {
        UsageReading r{0.0, 20.0, o.clock(), "planted"};
        r.fiveHourReported = false;
        r.shared = shared;
        return r;
    }
    bool said(const std::string& line) {
        std::lock_guard<std::mutex> lock(m);
        return lines.find(line) != std::string::npos;
    }
    int times(const std::string& line) {
        std::lock_guard<std::mutex> lock(m);
        return countOf(lines, line);
    }
    void until(const std::function<bool()>& came) {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (!came()) {
            if (std::chrono::steady_clock::now() >= end) {
                late = true;
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    // Held until the next song waits with this line, or has started beside this one (the fault).
    void untilNextWaits(const std::string& line) {
        const int before = sends;
        until([&] { return said(line) || sends > before; });
    }
    void untilTwoAtOnce() { untilAtOnce(2); }
    void untilAtOnce(int n) {
        until([this, n] { return peak >= n; });
    }
    fs::path attempt(int cell, int n = 1) const {
        return run / "cells" / (cell < 10 ? "00" + std::to_string(cell) : "0" + std::to_string(cell)) / ("attempt-" + std::to_string(n));
    }
    std::string events() const { return readFile(run / "events.log"); }
    std::vector<Cell> pool() const {
        std::vector<Cell> v;
        for (int i = 1; i <= songs; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
        return v;
    }
    Result<RunResult> go(const RunOptions& with);
    void approve() {
        RunOptions plan = o;
        plan.dryRun = true;
        const auto planned = go(plan);
        check(planned.ok() && writeConsent(run, planned.value().planSha256, t, kProgram).ok(), name + ": plan and consent");
        reads = 0;
    }
    Result<RunResult> start() {
        auto going = std::async(std::launch::async, [this] { return go(o); });
        if (going.wait_for(std::chrono::seconds(180)) != std::future_status::ready) {  // its threads can't be ended singly
            std::printf("FAIL %s: the run did not end within 180 s\n", name.c_str());
            std::fflush(stdout);
            std::_Exit(1);
        }
        return going.get();
    }
    std::string got(const Result<RunResult>& r) {
        return " (" + (r.ok() ? r.value().state + " " + r.value().code + " " + r.value().message : r.error().code + " " + r.error().message) + ", sends " +
               std::to_string(sends.load()) + ", most at once " + std::to_string(peak.load()) + (late ? ", a signal did not come within 30 s" : "") + ")\n" + lines;
    }
};
class Sender : public RouteSender {
public:
    explicit Sender(Rig& r) : r_(r) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        ++r_.sends;
        const int here = ++r_.inFlight;
        int old = r_.peak.load();
        while (here > old && !r_.peak.compare_exchange_weak(old, here)) {}
        SendOutcome out = r_.answer(r_.numbers.at(req.turns.front().text));
        --r_.inFlight;
        return out;
    }

private:
    Rig& r_;
};
class StandIn : public Route {
public:
    explicit StandIn(Rig& r) : r_(r) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<Sender>(r_); }

private:
    Rig& r_;
};
Result<RunResult> Rig::go(const RunOptions& with) {
    const auto cells = pool();
    for (const auto& c : cells) numbers[cellRequestText(c).value()] = c.number;
    return runFactory(arm, cells, "pool-sha", [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> { return std::unique_ptr<Route>(new StandIn(*this)); }, with);
}

// US1 scenarios 1 and 2: the first song alone; once it has given a figure, the others go side by side. No number of songs at once is named.
void firstAlone(const fs::path& root) {
    Rig r(root, "first-alone", 5);
    check(r.o.jobs == kDefaultJobs && kDefaultJobs >= 2, "first-alone: the default number of songs at once is used, and it is more than one");
    r.approve();
    std::atomic<int> besideFirst{0};
    std::string whileFirst;
    r.answer = [&](int n) {
        if (n == 1) {
            r.untilNextWaits(only(2));
            besideFirst = r.peak.load();
            r.until([&] {  // printed and shown one after the other
                std::lock_guard<std::mutex> lock(r.m);
                whileFirst = r.shown;
                return !whileFirst.empty() || r.sends > 1;
            });
            r.level = 14;
        } else {
            r.untilTwoAtOnce();
        }
        return good();
    };
    const auto res = r.start();
    check(!r.late && besideFirst == 1, "first-alone: the first song is made alone" + r.got(res));
    check(res.ok() && res.value().state == "done" && r.sends == 5 && r.peak >= 2, "first-alone: afterwards the songs go side by side, each once" + r.got(res));
    check(r.times("Only one song is being made for now") == 1 && r.times(only(2)) == 1, "first-alone: the reason is said once, not by every waiting job" + r.got(res));
    check(whileFirst == only(2) && r.cleared && r.shown.empty(), "first-alone: the studio shows it while the first song is made, and no longer: '" + whileFirst + "', then '" + r.shown + "'");
    const std::string ev = r.events();
    check(countOf(ev, "\tusage_wait_own\t2\t0\twaiting\t") == 1 && ev.find("estimate_five_hour=none from=none going=1") != std::string::npos, "first-alone: one event for the wait\n" + ev);
}

// FR-001, FR-003, SC-003: after a song has ended every waiting job looks again, not only the one whose song it was. Each case has more jobs
// waiting than one, and the first song ends only when all of them have looked (one reading for each look).
void allWaitingJobsLookAgain(const fs::path& root) {
    for (const bool planned : {false, true}) {  // true: MG-4573's own wait: 10% + 40 points for each of two songs fit under 95, a third one doesn't
        Rig r(root, planned ? "all-at-once-planned" : "all-at-once", 6, planned ? std::optional<double>(40) : std::nullopt);
        r.o.jobs = 5;
        r.approve();
        std::atomic<int> besideFirst{0};
        r.answer = [&](int n) {
            if (n == 1) {
                r.until([&] { return r.reads >= 5; });
                std::this_thread::sleep_for(std::chrono::milliseconds(300));  // the last of them is in its wait
                besideFirst = r.peak.load();
                r.level = 12;  // a song came in full and took about 2 points, or 1 beside another one: there is room for all
            } else {
                r.untilAtOnce(5);
            }
            return good();
        };
        const auto res = r.start();
        check(besideFirst == (planned ? 2 : 1), r.name + ": beside the first song: " + std::to_string(besideFirst.load()) + r.got(res));
        check(!r.late && res.ok() && res.value().state == "done" && r.sends == 6 && r.peak == 5, r.name + ": then all five jobs make a song, each song once" + r.got(res));
    }
}

// US1 scenario 5: a first song that ends without telling what a whole song uses makes no room for the others.
void firstTellsNothing(const fs::path& root) {
    struct Case {
        const char* name;
        std::function<SendOutcome()> reply;
        double rise;
        bool noTime;  // it starts and ends in the same second
    };
    for (const Case& c : {Case{"failed", [] { return bad(FailureKind::MalformedResponse, "cli.malformed"); }, 1, false},
                          Case{"timed-out", [] { return bad(FailureKind::Timeout, "cli.timeout"); }, 1, false},
                          Case{"declined", [] { return bad(FailureKind::Refusal, "cli.refusal"); }, 1, false},
                          Case{"cut-off", [] { SendOutcome o = good(); o.response.stopReason = StopReason::MaxTokens; return o; }, 1, false},
                          Case{"no-rise", [] { return good(); }, 0, false}, Case{"no-whole-second", [] { return good(); }, 4, true}}) {
        Rig r(root, std::string("first-") + c.name, 3);
        r.approve();
        r.frozen = c.noTime;
        r.answer = [&](int n) {
            if (n == 1) r.untilNextWaits(only(2));
            if (n == 2) r.untilNextWaits(only(3));
            if (n == 1) r.level = r.level + c.rise;
            return n == 1 ? c.reply() : good();
        };
        const auto res = r.start();
        check(!r.late && r.sends == 3 && r.peak == 1, r.name + ": the next song goes alone too" + r.got(res));
        check(r.times(only(2)) == 1 && r.times(only(3)) == 1 && countOf(r.events(), "\tusage_wait_own\t") == 2, r.name + ": the reason once for each waiting song" + r.got(res));
    }
}

// US1 scenario 4 (M3, ruling 531): the login shows no five-hour figure. It may appear only with the first message, so the first song goes alone
// here too. When a song has come in full and there is still no figure, the login has none, and the songs go side by side.
void noFiveHourFigure(const fs::path& root) {
    for (const std::string why : {"shared", "typed", "first-failed"}) {
        Rig r(root, "no-five-hour-figure-" + why, 5);
        r.approve();
        r.figures = [&](int) { return r.weeklyOnly(why != "typed"); };  // typed: a source without a full report of its own
        if (why != "typed") r.o.usageFull = [&](std::int64_t) { return std::optional<UsageReading>(r.weeklyOnly(false)); };
        const int whole = why == "first-failed" ? 2 : 1;  // the first song that comes in full
        std::atomic<int> alone{0};
        r.answer = [&](int n) {
            if (n > whole) {
                r.untilTwoAtOnce();
                return good();
            }
            r.untilNextWaits(only(n + 1));
            alone = r.peak.load();
            return n < whole ? bad(FailureKind::MalformedResponse, "cli.malformed") : good();
        };
        const auto res = r.start();
        check(!r.late && alone == 1, r.name + ": one song at a time until one has come in full" + r.got(res));
        check(res.ok() && r.sends == 5 && r.peak >= 2, r.name + ": then side by side, each song once" + r.got(res));
        check(r.times("for now: this run can't tell yet") == whole, r.name + ": the reason is said for each song that waited" + r.got(res));
    }
    Rig r(root, "no-five-hour-figure-started-again", 4);  // the folder holds a song that came in full and showed no figure
    r.approve();
    r.figures = [&](int) { return r.weeklyOnly(false); };
    r.o.capCells = 1;
    const auto first = r.start();
    check(r.sends == 1 && first.ok() && first.value().code == "factory.cap", r.name + ": one song in the folder" + r.got(first));
    r.o.capCells.reset();
    r.answer = [&](int) {
        r.untilTwoAtOnce();
        return good();
    };
    const auto res = r.start();
    check(!r.late && res.ok() && res.value().state == "done" && r.sends == 4 && r.peak >= 2 && !r.said("can't tell yet"), r.name + ": no song has to go alone" + r.got(res));
}

// Ruling 533: the use of one song is known, but the full report shows no five-hour figure to compare it with. The batch doesn't pause without an
// end: it makes one song at a time, each after a new report, until a figure appears. Red before: paused with factory.usage_unknown.
void knownUseWithoutAFigure(const fs::path& root) {
    for (const std::string how : {"planned", "from-the-folder"}) {
        const bool planned = how == "planned";
        Rig r(root, "known-use-no-figure-" + how, 6, planned ? std::optional<double>(4) : std::nullopt);
        r.approve();
        int made = 0;
        if (!planned) {  // a song that came in full with its figure is in the folder
            r.o.capCells = 1;
            r.answer = [&](int) {
                r.level = 14;
                return good();
            };
            const auto first = r.start();
            check(r.sends == 1 && first.ok() && first.value().code == "factory.cap", r.name + ": one song in the folder" + r.got(first));
            r.o.capCells.reset();
            made = 1;
        }
        std::atomic<bool> comes{false};
        std::atomic<int> reports{0}, last{0}, sameReport{0}, atOnce{0};
        r.figures = [&](int) { return comes ? r.now() : r.weeklyOnly(true); };
        r.o.usageFull = [&](std::int64_t) {
            ++reports;
            return std::optional<UsageReading>(comes ? r.now() : r.weeklyOnly(false));
        };
        const int c = made + 3;  // the figure appears while this song is made
        r.answer = [&, c](int n) {
            if (n > c) {
                r.untilTwoAtOnce();
                return good();
            }
            if (last.exchange(reports) == reports) ++sameReport;
            r.untilNextWaits("Only one song is being made for now: " + kNoFigure + ". Cell " + std::to_string(n + 1) + " waits until that song has ended.");
            atOnce = r.peak.load();
            if (n == c) comes = true;
            return good();
        };
        const auto res = r.start();
        check(!r.late && atOnce == 1 && sameReport == 0, r.name + ": one song at a time, each after a new report" + r.got(res));
        check(res.ok() && res.value().state == "done" && r.sends == 6 && r.peak >= 2, r.name + ": side by side once a figure is there, each song once" + r.got(res));
        check(r.times(kNoFigure) == 3 && !r.said("can't tell yet"), r.name + ": the reason once for each waiting song" + r.got(res));
    }
    Rig r(root, "known-use-old-typed-figures", 3, 4);  // figures typed in before the last song ended are no new report
    r.approve();
    const UsageReading typed = r.weeklyOnly(false);
    r.figures = [&](int) { return typed; };
    r.o.jobs = 1;
    const auto res = r.start();
    check(res.ok() && res.value().state == "paused" && res.value().code == "factory.usage_unknown" && r.sends == 1, r.name + ": paused after one song" + r.got(res));
}

// US1 scenarios 3 and 6: the use is known: as before, side by side from the first song on.
void sideBySide(const fs::path& root) {
    {
        Rig r(root, "side-planned", 3, 0.5);
        r.approve();
        r.answer = [&](int) {
            r.untilTwoAtOnce();
            return good();
        };
        const auto res = r.start();
        check(!r.late && res.ok() && res.value().state == "done" && r.sends == 3 && r.peak >= 2, r.name + ": side by side from the first song on" + r.got(res));
        check(!r.said("for now: this run can't tell yet") && countOf(r.events(), "\tusage_wait_own\t") == 0, r.name + ": nothing is said" + r.got(res));
    }
    Rig r(root, "side-started-again", 4);  // the folder holds a song that came in full, with its figure
    r.approve();
    r.answer = [&](int n) {
        if (n == 1) r.level = 14;
        else r.untilTwoAtOnce();
        return good();
    };
    r.o.capCells = 1;
    const auto first = r.start();
    check(r.sends == 1 && first.ok() && first.value().code == "factory.cap", "started again: one song in the folder" + r.got(first));
    r.o.capCells.reset();
    const auto res = r.start();
    check(!r.late && res.ok() && res.value().state == "done" && r.sends == 4 && r.peak >= 2 && !r.said("for now: this run can't tell yet"),
          "started again: no song has to go alone" + r.got(res));
}

// B2, money: planned 4 points, limit 95, 80%: three songs fit. One of them fails early, its share of the use is about 0.3. That is no whole
// song, so the plan's number still counts: at 81% three songs fit, not eight (which would need about 32 points).
void failedSongBesidePlannedUse(const fs::path& root) {
    Rig r(root, "failed-beside-planned", 9, 4);
    r.level = 80;
    r.approve();
    std::atomic<int> atOnce{0}, looked{0};
    r.answer = [&](int n) {
        if (n == 1) {
            r.until([&] { return r.peak >= 3 && r.reads >= r.o.jobs; });  // three are being made, the others have looked
            r.level = 81;
            return bad(FailureKind::MalformedResponse, "cli.malformed");
        }
        if (n <= 4) {
            r.until([&] { return r.said("cell 5 waits for one of them to end") || r.peak > 3; });
            atOnce = r.peak.load();
            ++looked;
            r.until([&] { return looked >= 3; });  // none of them ends before all have looked
        }
        return good();  // from here on whole songs tell the use
    };
    const auto res = r.start();
    check(!r.late && atOnce == 3 && r.sends == 9, "failed-beside-planned: after the failed song three at once, not eight: " + std::to_string(atOnce.load()) + r.got(res));
    check(r.said("81% + about 4 points for one song (the planned use of one song)"), "failed-beside-planned: the plan's number counts" + r.got(res));
}

// Edge case: the login seems to have no five-hour figure, two songs go side by side, and then the figure appears. No further song starts until
// both have ended, and then one goes alone.
// `slow`: a slow machine, planted: the runner's lock is too old when song 3 looks for the last time, so its usage is read once more.
void figureComesLater(const fs::path& root, bool slow) {
    Rig r(root, slow ? "figure-comes-later-slow" : "figure-comes-later", 5);
    r.approve();
    std::atomic<bool> delayed{false};
    if (slow)
        r.o.clock = [&] {
            if (!delayed && fs::exists(r.attempt(3)) && !delayed.exchange(true)) r.t += 95;  // more than a lock may be old at a start
            return ++r.t;
        };
    // The figure is there once songs 2 and 3 are booked, but not for a job whose own song is booked and not yet sent: that song's last look
    // would find it beside another song, and the run would pause (MG-5245). Song 4's first look finds it, also before song 3 is sent.
    std::mutex jobs;
    std::map<int, std::thread::id> looked;  // which job looked last before this song was booked: the job that has it
    std::array<std::atomic<bool>, 6> sent{};
    const auto comes = [&] {
        std::lock_guard<std::mutex> lock(jobs);
        const auto me = std::this_thread::get_id();
        int next = 1;
        for (; next <= 5 && fs::exists(r.attempt(next)); ++next)
            if (const auto l = looked.find(next); l != looked.end() && l->second == me && !sent[static_cast<std::size_t>(next)]) return false;
        looked[next] = me;
        return next > 3;
    };
    r.o.usageFull = [&](std::int64_t) { return std::optional<UsageReading>(comes() ? r.now() : r.weeklyOnly(false)); };
    r.figures = [&](int) { return comes() ? r.now() : r.weeklyOnly(true); };
    std::atomic<bool> oneEnds{false};
    r.answer = [&](int n) {
        sent[static_cast<std::size_t>(n)] = true;
        if (n == 1) r.untilNextWaits(only(2));
        if (n == 2 || n == 3) {
            r.until([&] { return (r.said(several(4, 2)) && r.peak >= 2) || r.sends > 3; });  // song 4 may wait before song 3 is sent
            if (oneEnds.exchange(true)) {  // one after the other: song 4 looks again and waits for the second one too
                r.until([&] { return countOf(r.events(), "\tend\t") >= 2; });
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }
        if (n == 4) r.untilNextWaits(only(5));
        return good();
    };
    const auto res = r.start();
    check(!r.late && res.ok() && r.sends == 5 && r.peak == 2, r.name + ": two songs side by side, then one at a time" + r.got(res));
    check(r.times(several(4, 2)) == 1 && r.times("Cell 4 waits") == 1 && r.times(only(5)) == 1, r.name + ": the reason, once for each waiting song" + r.got(res));
}

// US3 scenario 4: a stop during the wait: no second song starts, and the first one is stored.
void stopWhileWaiting(const fs::path& root) {
    Rig r(root, "stop-while-waiting", 3);
    r.approve();
    r.answer = [&](int n) {
        if (n == 1) {
            r.untilNextWaits(only(2));
            writeFile(r.run / "STOP", "");
        }
        return good();
    };
    const auto res = r.start();
    check(!r.late && res.ok() && res.value().code == "factory.stop_file" && r.sends == 1 && !fs::exists(r.attempt(2)), "stop-while-waiting: no second song" + r.got(res));
    check(r.shown.empty() && Json::parse(readFile(r.attempt(1) / "record.json")).value()["state"].asString() == "replied", "stop-while-waiting: song 1 is stored, the line is gone");
}

// US2: no figure and no full reading: nothing is sent, also when no song's use is known yet.
void noFullReading(const fs::path& root) {
    for (const std::string how : {"throws", "nothing", "not-valid", "from-a-reply"}) {
        Rig r(root, "no-full-reading-" + how, 2);
        r.approve();
        r.figures = [&](int) { return r.weeklyOnly(true); };
        if (how != "from-a-reply")  // there: a source with no full report at all, whose shared reading comes from a reply
            r.o.usageFull = [&, how](std::int64_t) -> std::optional<UsageReading> {
                if (how == "throws") throw std::runtime_error("planted");
                if (how == "nothing") return std::nullopt;
                UsageReading none;
                none.failureNote = "planted: the report could not be read";
                return none;
            };
        const auto res = r.start();
        check(res.ok() && res.value().state == "paused" && res.value().code == "factory.usage_unknown" && res.value().exitCode == 4 && r.sends == 0 && !fs::exists(r.attempt(1)),
              r.name + ": paused, nothing sent" + r.got(res));
        check(how == "not-valid" || (res.ok() && res.value().message.find("no five-hour usage figure could be read before cell 1; this song was not sent") != std::string::npos),
              r.name + ": the reason" + r.got(res));
    }
    Rig r(root, "no-full-reading-then-one", 2);  // with "wait for the reset": asked again, and sent once a figure comes
    r.approve();
    r.o.waitForReset = true;
    r.o.resetTickMs = 1;
    r.o.resetPollSeconds = 5;
    r.o.usageFull = [&](std::int64_t) { return r.reads <= 1 ? std::nullopt : std::optional<UsageReading>(r.now()); };
    r.figures = [&](int k) { return k <= 1 ? r.weeklyOnly(true) : r.now(); };
    std::atomic<int> sentAtReading{0};
    r.answer = [&](int n) {
        if (n == 1) sentAtReading = r.reads.load();
        return good();
    };
    const auto res = r.start();
    check(res.ok() && res.value().state == "done" && r.sends == 2 && sentAtReading >= 2, "no-full-reading-then-one: waited, then sent once each" + r.got(res));
}

// M1: a batch that is started again takes no shared figure that may be from before the last song of the runner before it. With a planned use
// up to eight songs would start on it, as if the songs of that runner had used nothing.
void oldSharedFigureAfterARestart(const fs::path& root) {
    Rig r(root, "old-shared-figure", 4, 0.5);
    r.approve();
    r.o.capCells = 1;
    const auto first = r.start();
    check(first.ok() && first.value().code == "factory.cap" && r.sends == 1, "old-shared-figure: one song is made" + r.got(first));
    const std::int64_t began = Json::parse(readFile(r.attempt(1) / "record.json")).value()["started_at"].asInt();
    r.o.capCells.reset();
    r.figures = [&](int) {  // read by another program in the second in which song 1 began
        UsageReading u = r.now();
        u.readAt = began;
        u.shared = true;
        return u;
    };
    std::atomic<std::int64_t> asked{0};
    r.o.usageFull = [&](std::int64_t notBefore) -> std::optional<UsageReading> {
        asked = notBefore;
        return std::nullopt;
    };
    const auto none = r.start();
    check(none.ok() && none.value().state == "paused" && none.value().code == "factory.usage_unknown" && r.sends == 1 && !fs::exists(r.attempt(2)),
          "old-shared-figure: without a new report nothing goes out on the old figure" + r.got(none));
    check(asked > began, "old-shared-figure: a report from after that song's start is asked for");
    r.level = 94.8;  // the window is nearly used up by now; the old figure says 10%
    r.o.usageFull = [&](std::int64_t) { return std::optional<UsageReading>(r.now()); };
    const auto full = r.start();
    check(full.ok() && full.value().code == "factory.usage_headroom_five_hour" && r.sends == 1, "old-shared-figure: the new report decides" + r.got(full));
}
}  // namespace

MG_TEST_MAIN(factory_first_song_alone_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_first_song_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    firstAlone(root);
    allWaitingJobsLookAgain(root);
    firstTellsNothing(root);
    noFiveHourFigure(root);
    knownUseWithoutAFigure(root);
    sideBySide(root);
    failedSongBesidePlannedUse(root);
    figureComesLater(root, false);
    figureComesLater(root, true);
    stopWhileWaiting(root);
    noFullReading(root);
    oldSharedFigureAfterARestart(root);
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_first_song_alone_check: OK\n");
    return failures == 0 ? 0 : 1;
}
