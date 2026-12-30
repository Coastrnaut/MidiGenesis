// MG-3675 Qt-free drills: the factory runner's unattended-readiness safeguards over a planted route (no program is
// started, no model is called, no connection is opened). Drills: a stale-claim race leaves one owner and the loser
// sends nothing; a superseded runner refuses its next send, heartbeat and lock removal; consent stale by plan, CLI
// version, age and binary; a changed pool after consent; after-send settlement missing, failing and typed-in; a reader
// answering in the same second as parallel sends (per-send sequence); a reading taken before a send; a kill during send
// and after the reply before the final record (recovery.json, the record never rewritten, nothing resent); the first
// record write failing (disk full); QUIET and gate.lock hold every start with EST lines; malformed reply, usage limit and
// refusal classes.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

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
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) { return Json::parse(readFile(p)).value(); }
// An exception in a drill thread is a named failure, never a silent end of the program.
void guarded(const char* what, const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        std::printf("FAIL %s: exception %s\n", what, e.what());
        ++failures;
    }
}
bool denyListing(const fs::path& dir, bool deny) {
#ifdef _WIN32
    const std::string cmd = "icacls \"" + dir.string() + "\" " + (deny ? "/deny *S-1-1-0:(RD)" : "/remove:d *S-1-1-0") + " >NUL 2>&1";
    return std::system(cmd.c_str()) == 0;
#else
    std::error_code ec;
    fs::permissions(dir, deny ? fs::perms::owner_exec : fs::perms::owner_all, ec);
    return !ec;
#endif
}
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }
// Waits (at most 30 s) until a file holds a text: drills never depend on how fast a loaded machine starts a run.
void waitFor(const fs::path& p, const std::string& what) {
    for (int i = 0; i < 3000 && !has(readFile(p), what); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    return v;
}

struct Planted {
    std::atomic<int> sends{0};
    int delayMs = 10;
    bool subscription = true;
    std::string cliVersion;
    std::function<SendOutcome(int cell)> answer;
    std::map<std::string, int> numberByText;
    std::function<void(const fs::path& attemptDir)> onFolder;  // called before the answer
};
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path& dir) override {
        ++p_.sends;
        if (p_.onFolder) p_.onFolder(dir);
        std::this_thread::sleep_for(std::chrono::milliseconds(p_.delayMs));
        return p_.answer(p_.numberByText.at(req.turns.front().text));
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
    Json identity() const override {
        Json j(JsonObject{{"route", Json("planted")}});
        if (!p_.cliVersion.empty()) j["cli_version"] = Json(p_.cliVersion);
        return j;
    }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<PlantedSender>(p_); }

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

Arm mockArm(const fs::path& dir) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

const std::int64_t kT0 = 1800000000;

// A run folder with a plan, a consent for it and a usage source that always answers fresh (unless told otherwise).
struct Drill {
    fs::path run;
    Planted planted;
    std::int64_t clock = kT0;
    std::function<std::optional<UsageReading>()> usage;
    Drill(const fs::path& r) : run(r) {
        planted.answer = [](int) { return ok("SONG \"x\"\n"); };
        usage = [this]() -> std::optional<UsageReading> { return UsageReading{10.0, 20.0, clock, "cli-usage-text"}; };
    }
    Result<RunResult> go(const Arm& arm, const std::vector<Cell>& cells, RunOptions o = {}) {
        for (const auto& c : cells) planted.numberByText[cellRequestText(c).value()] = c.number;
        o.runDir = run;
        if (o.programSha256.empty() || o.programSha256 == "unknown") o.programSha256 = kTestProgramSha256;  // MG-4369 (the default is "unknown")
        if (!o.clock) o.clock = [this] { return clock; };
        if (!o.usage && usage) o.usage = usage;
        RouteResolver r = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(planted));
        };
        return runFactory(arm, cells, "pool-sha", r, o);
    }
    std::string plan(const Arm& arm, int n) {
        RunOptions o;
        o.dryRun = true;
        return go(arm, pool(n), o).value().planSha256;
    }
    void consent(const Arm& arm, int n) { (void)writeConsent(run, plan(arm, n), clock, kTestProgramSha256); }
};

}  // namespace

MG_TEST_MAIN(factory_drills_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_drills_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    const Arm arm = mockArm(root);
    const long long self = platform::currentProcessId();
    const Liveness real{[self](long long pid, const std::string&) { return pid == self; }, "test-host"};

    // --- ownership: 20 planted stale-claim races (a dead holder, an old claim) leave exactly one owner each time
    for (int i = 0; i < 20; ++i) {
        const fs::path d = root / ("race" + std::to_string(i));
        fs::create_directories(d / "runner.lock.claim");
        fs::last_write_time(d / "runner.lock.claim", fs::file_time_type::clock::now() - std::chrono::hours(1));
        writeFile(d / "runner.lock", R"({"pid":999999991,"start_time":"","host":"test-host","started_at":1,"heartbeat_at":1,"owner":"dead","epoch":4})");
        std::atomic<int> owners{0}, busy{0};
        std::vector<std::thread> t;
        for (int k = 0; k < 2; ++k)
            t.emplace_back([&] {
                guarded("lock race", [&] {
                    auto r = takeRunnerLock(d, kT0, real);
                    if (r.ok()) ++owners;
                    else if (r.error().code == "factory.runner_busy") ++busy;
                });
            });
        for (auto& x : t) x.join();
        check(owners == 1 && busy == 1, "race " + std::to_string(i) + ": exactly one owner, the other runner_busy");
        check(readJson(d / "runner.lock")["epoch"].asInt() == 5, "race " + std::to_string(i) + ": the epoch rose by one");
    }
    // the loser of a run race sends nothing
    {
        Drill a(root / "runrace");
        a.planted.subscription = false;
        a.planted.delayMs = 1000;
        Drill b(a.run);
        b.planted.subscription = false;
        std::optional<Result<RunResult>> ra, rb;
        std::thread ta([&] { guarded("run race", [&] { ra = a.go(arm, pool(2)); }); });
        // Start b only once a is sending (so it holds the lock), bounded at 30 s. A fixed 50 ms sleep let a thread that
        // started late on a loaded CI runner find b already done, and both runs then succeeded.
        for (int w = 0; w < 3000 && a.planted.sends == 0 && !ra; ++w) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        rb = b.go(arm, pool(2));
        ta.join();
        // Either runner may take the lock first on a loaded machine: exactly one runs, the other is refused and sends nothing.
        const bool aWon = ra && ra->ok() && ra->value().state == "done" && rb && !rb->ok() && rb->error().code == "factory.runner_busy" &&
                          b.planted.sends == 0;
        const bool bWon = rb && rb->ok() && rb->value().state == "done" && ra && !ra->ok() && ra->error().code == "factory.runner_busy" &&
                          a.planted.sends == 0;
        check(aWon != bWon && a.planted.sends + b.planted.sends == 2,
              "two runners on one folder: one runs, the loser is refused and sends nothing");
    }

    // --- a superseded runner refuses its next send, heartbeat and lock removal; the new lock is left byte-identical
    {
        Drill d(root / "superseded");
        d.planted.subscription = false;
        const std::string other = R"({"pid":)" + std::to_string(self) +
                                  R"(,"start_time":"","host":"test-host","started_at":1,"heartbeat_at":1,"owner":"another-runner","epoch":99})";
        d.planted.answer = [&](int n) {
            if (n == 1) writeFile(d.run / "runner.lock", other);  // another runner takes the folder over during cell 1
            return ok("SONG \"x\"\n");
        };
        RunOptions o;
        o.jobs = 1;
        auto r = d.go(arm, pool(3), o);
        check(r.ok() && r.value().code == "factory.runner_superseded" && r.value().exitCode == 5 && d.planted.sends == 1,
              "superseded after cell 1: stopped, no further send");
        check(readFile(d.run / "runner.lock") == other, "the new owner's lock is never removed or rewritten");
        check(heartbeatRunnerLock(d.run, kT0, "mine").error().code == "factory.runner_superseded", "a superseded heartbeat is refused");
        releaseRunnerLock(d.run, "mine");
        check(readFile(d.run / "runner.lock") == other, "a superseded cleanup leaves the lock");
        check(has(readFile(d.run / "events.log"), "superseded"), "the superseded stop is logged");
    }

    // --- consent stale: age, plan, CLI version, binary; a changed pool after consent
    {
        Drill d(root / "consent");
        const std::string sha = d.plan(arm, 2);
        (void)writeConsent(d.run, sha, kT0 - 90000, kTestProgramSha256);
        auto age = d.go(arm, pool(2));
        check(age.ok() && age.value().code == "consent.stale" && has(age.value().message, "(age)") && age.value().exitCode == 4 &&
                  d.planted.sends == 0, "consent older than 24 h: paused, nothing sent");
        RunOptions week;
        week.consentMaxAgeSeconds = 168 * 3600;
        auto longer = d.go(arm, pool(2), week);
        check(longer.ok() && longer.value().state == "done", "a longer age limit (--consent-max-age-hours) covers it");

        Drill p(root / "consent-plan");
        p.consent(arm, 2);
        Json c = readJson(p.run / "consent.json");
        c["plan_sha256"] = Json(std::string(64, 'a'));
        writeFile(p.run / "consent.json", c.dump());
        auto plan = p.go(arm, pool(2));
        check(plan.ok() && plan.value().code == "consent.stale" && has(plan.value().message, "(plan)") && p.planted.sends == 0,
              "consent for another plan: refused");

        Drill v(root / "consent-cli");
        v.consent(arm, 2);
        v.planted.cliVersion = "9.9.9";  // the route reports a CLI version the consent did not name
        auto cli = v.go(arm, pool(2));
        check(cli.ok() && cli.value().code == "consent.stale" && has(cli.value().message, "(cli_version)") && v.planted.sends == 0,
              "a changed CLI version: refused");

        Drill b(root / "consent-binary");
        b.consent(arm, 2);
        RunOptions other;
        other.programSha256 = std::string(64, 'b');
        auto bin = b.go(arm, pool(2), other);
        check(bin.ok() && bin.value().code == "consent.stale" && has(bin.value().message, "(binary)") && b.planted.sends == 0,
              "a different program binary: refused");
        // MG-4369 FR-013: an empty or unreadable sum, on either side, is never a match
        {
            Json given = readJson(b.run / "consent.json");
            const std::string planSha = given["plan_sha256"].asString();
            const std::int64_t at = given["accepted_at"].asInt();
            check(consentStale(given, planSha, "", kTestProgramSha256, at, 3600).empty(), "the same sum on both sides: covered");
            check(consentStale(given, planSha, "", "", at, 3600) == "binary", "the run names no sum: binary");
            check(consentStale(given, planSha, "", "unknown", at, 3600) == "binary", "the run's sum is unreadable: binary");
            for (const char* planted : {"", "unknown"}) {
                Json e = given;
                e["binary_sha256"] = Json(std::string(planted));
                check(consentStale(e, planSha, "", kTestProgramSha256, at, 3600) == "binary",
                      std::string("the consent names the sum '") + planted + "': binary");
            }
        }

        Drill m(root / "consent-pool");
        m.consent(arm, 2);
        auto changed = m.go(arm, pool(3));
        check(!changed.ok() && changed.error().code == "factory.mixed" && m.planted.sends == 0,
              "a changed pool after consent: refused before any send");
    }

    // --- settlement: a missing, failing or typed-in after-send reading leaves the receipt unsettled and pauses
    {
        Drill d(root / "settle-missing");
        d.consent(arm, 3);
        int calls = 0;
        d.usage = [&]() -> std::optional<UsageReading> {
            if (++calls == 1) return UsageReading{10.0, 20.0, d.clock, "cli-usage-text"};
            return std::nullopt;
        };
        RunOptions o;
        o.jobs = 1;
        auto r = d.go(arm, pool(3), o);
        check(r.ok() && r.value().code == "factory.usage_unsettled" && r.value().exitCode == 4 && d.planted.sends == 1,
              "a missing after-send reading: paused after one send");
        const Json rec = readJson(d.run / "cells" / "001" / "attempt-1" / "record.json");
        check(!rec["budget"]["settled"].asBool(true) && rec["budget"]["usage_after"].isNull(), "the receipt records settled false");
        check(rec["budget"]["usage_source"].asString() == "cli-usage-text" && !rec["budget"]["source_documented"].asBool(true),
              "owner decision 218: a /usage text reading is recorded as cli-usage-text, undocumented");

        Drill f(root / "settle-throws");
        f.consent(arm, 2);
        int fc = 0;
        f.usage = [&]() -> std::optional<UsageReading> {
            if (++fc > 1) throw std::runtime_error("reader failed");
            return UsageReading{10.0, 20.0, f.clock, "cli-usage-text"};
        };
        auto fr = f.go(arm, pool(2), o);
        check(fr.ok() && fr.value().code == "factory.usage_unsettled" && f.planted.sends == 1, "a failing after-send reader: paused");

        Drill t(root / "settle-typed");
        t.consent(arm, 2);
        t.usage = nullptr;
        (void)writeUsage(t.run, 10, 20, t.clock);
        auto tr = t.go(arm, pool(2), o);
        check(tr.ok() && tr.value().code == "factory.usage_unsettled" && t.planted.sends == 1, "a typed-in reading never settles");
        auto again = t.go(arm, pool(2), o);
        check(again.ok() && again.value().code == "factory.usage_stale" && t.planted.sends == 1,
              "the typed-in reading taken before that send never allows another start (named refusal)");
        fs::remove(t.run / "usage.json");
        auto none = t.go(arm, pool(2), o);
        check(none.ok() && none.value().code == "factory.usage_unknown" && t.planted.sends == 1, "no reading: a named refusal, no send");
        (void)writeUsage(t.run, 10, 20, t.clock);  // taken after the send: sends_seen 1
        auto fresh = t.go(arm, pool(2), o);
        check(fresh.ok() && t.planted.sends == 2, "a typed-in reading taken after the last send allows one start");
    }

    // --- same-second reader with parallel sends: fresh by sequence, never usage_stale
    {
        Drill d(root / "same-second");
        Arm sideBySide = arm;
        sideBySide.usagePointsPerSong = 0.1;  // MG-5323: planned, so that songs go side by side from the start
        d.consent(sideBySide, 8);
        d.planted.delayMs = 50;
        RunOptions o;
        o.jobs = 4;
        auto r = d.go(sideBySide, pool(8), o);  // the clock and every reading stay in the same second
        check(r.ok() && r.value().state == "done" && d.planted.sends == 8, "jobs 4, 8 sends, one second: no usage_stale");
        check(!has(readFile(d.run / "events.log"), "usage_stale"), "no stale pause logged");
    }

    // --- recovery: a kill during send, and after the reply before the final record
    {
        Drill d(root / "kill-send");
        d.planted.subscription = false;
        RunOptions plan;
        plan.dryRun = true;
        (void)d.go(arm, pool(2), plan);
        const fs::path rec = d.run / "cells" / "001" / "attempt-1" / "record.json";
        writeFile(rec, R"({"schema":"mg.factory.attempt/1","cell":1,"attempt":1,"state":"sending","started_at":1800000000})");
        writeFile(d.run / "events.log", "2027-01-15T08:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
        const std::string before = readFile(rec);
        auto r = d.go(arm, pool(2));
        check(r.ok() && d.planted.sends == 1 && readFile(rec) == before, "a kill during send: never resent, record.json not rewritten");
        const Json rv = readJson(d.run / "cells" / "001" / "attempt-1" / "recovery.json");
        check(rv["schema"].asString() == kRecoverySchema && rv["state"].asString() == "uncertain" &&
                  rv["code"].asString() == "factory.runner_gone", "the recovery is a new file");
        auto states = cellStates(d.run);
        check(states.ok() && states.value()[0].state == "uncertain" && states.value()[0].code == "factory.runner_gone",
              "status reads the recovery as the outcome");
        auto att = attention(d.run, kT0, kDefaultStallSeconds);
        check(att.ok() && has(att.value().dump(), "rerun --cell 1"), "the uncertain cell is listed for a person");
        check(has(readFile(d.run / "events.log"), "\tuncertain\t1\t1\t"), "the recovery is an event");

        Drill k(root / "kill-reply");
        k.planted.subscription = false;
        RunOptions seam;
        seam.jobs = 1;
        seam.failWriteAt = 2;  // the final record write of cell 1 fails after the reply is saved
        auto kr = k.go(arm, pool(2), seam);
        check(kr.ok() && kr.value().state == "stopped" && kr.value().code == "factory.io" && k.planted.sends == 1,
              "the final write fails: the run stops");
        const fs::path krec = k.run / "cells" / "001" / "attempt-1" / "record.json";
        const std::string kept = readFile(krec);
        check(fs::exists(k.run / "cells" / "001" / "attempt-1" / "reply.txt"), "the saved reply is kept for the person");
        auto restart = k.go(arm, pool(2));
        check(restart.ok() && k.planted.sends == 2 && readFile(krec) == kept &&
                  fs::exists(k.run / "cells" / "001" / "attempt-1" / "recovery.json"),
              "the restart: cell 1 recovered from disk and not resent, cell 2 sent");
        auto kstates = cellStates(k.run);  // MG-1373: the saved reply was checked against its receipt and kept
        check(kstates.ok() && kstates.value()[0].state == "replied" && kstates.value()[0].code == "factory.recovered_from_disk",
              "the restart reads cell 1 replied from disk");

        // MG-3930: neither the reply nor the record can be written after the send
        Drill b(root / "nothing-after-send");
        b.planted.subscription = false;
        b.planted.onFolder = [](const fs::path& dir) { fs::create_directories(dir / "reply.txt" / "in-the-way"); };
        auto br = b.go(arm, pool(2), seam);
        check(br.ok() && br.value().state == "stopped" && br.value().code == "factory.io" && br.value().exitCode == 5 && b.planted.sends == 1,
              "nothing can be written after the send: stopped, exit code 5");
        b.planted.onFolder = nullptr;
        auto bn = b.go(arm, pool(2));
        check(bn.ok() && b.planted.sends == 2 && !fs::exists(b.run / "cells" / "001" / "attempt-2") && cellStates(b.run).value()[0].state == "uncertain",
              "the next run: this cell is uncertain and not sent again");

        Drill w(root / "disk-full");
        w.planted.subscription = false;
        RunOptions first;
        first.failWriteAt = 1;
        auto wr = w.go(arm, pool(2), first);
        check(wr.ok() && wr.value().state == "stopped" && w.planted.sends == 0, "the first record write fails: nothing sent");
        check(w.go(arm, pool(2)).ok() && w.planted.sends == 2, "MG-4833: nothing was sent, so the next run needs no decision and sends both songs");

        // MG-4362 US5: a kill during the send can't lose that it went out, because the record is stored before it starts.
        Drill s(root / "stored-before-send");
        s.planted.subscription = false;
        int stored = 0;
        s.planted.onFolder = [&](const fs::path& dir) {
            if (has(readFile(dir / "record.json"), "\"sending\"")) ++stored;
        };
        RunOptions one;
        one.jobs = 1;
        check(s.go(arm, pool(2), one).ok() && s.planted.sends == 2 && stored == 2, "the attempt record is on the disk when the send starts");

        Drill e(root / "events-unsaved");  // MG-4707 FR-005
        e.planted.subscription = false;
        RunOptions noEvent;
        noEvent.failStartEvent = true;
        auto er = e.go(arm, pool(2), noEvent);
        check(er.ok() && er.value().state == "stopped" && er.value().code == "factory.event_unsaved" && e.planted.sends == 0,
              "MG-4707: the start event cannot be written: stopped factory.event_unsaved, nothing sent");
        // Research second read (FR-005): nothing was sent, so no attempt is recorded; the next run sends both cells.
        auto es = cellStates(e.run);
        check(es.ok() && !es.value().empty() && es.value()[0].attempt == 0 && es.value()[0].state != "uncertain",
              "MG-4707: the unsent cell has no attempt and is never uncertain");
        auto again = e.go(arm, pool(2), RunOptions{});
        check(again.ok() && again.value().state == "done" && e.planted.sends == 2,
              "MG-4707: the next run sends exactly the 2 cells, the held one included");
    }

    // --- quiet windows: QUIET and gate.lock hold every start; the wait is logged in EST; STOP ends it
    {
        const fs::path q = root / "tokens";
        fs::create_directories(q);
        Drill d(root / "quiet");
        d.planted.subscription = false;
        writeFile(q / "QUIET", "");
        RunOptions o;
        o.quietDir = q;
        o.quietPollMs = 20;
        std::optional<Result<RunResult>> r;
        std::thread t([&] { guarded("quiet", [&] { r = d.go(arm, pool(2), o); }); });
        waitFor(d.run / "events.log", "quiet_wait");
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        check(d.planted.sends == 0, "QUIET present: no send starts");
        fs::remove(q / "QUIET");
        t.join();
        check(r && r->ok() && r->value().state == "done" && d.planted.sends == 2, "QUIET removed: the run goes on");
        const std::string ev = readFile(d.run / "events.log");
        check(has(ev, "quiet_wait") && has(ev, "quiet_end") && has(ev, " EST"), "the wait start and end are logged in EST");

        Drill g(root / "gate-lock");
        g.planted.subscription = false;
        writeFile(q / "gate.lock", "");
        std::optional<Result<RunResult>> gr;
        std::thread gt([&] { guarded("gate.lock", [&] { gr = g.go(arm, pool(2), o); }); });
        waitFor(g.run / "events.log", "quiet_wait");
        check(g.planted.sends == 0, "gate.lock held: no send starts");
        writeFile(g.run / "STOP", "");
        gt.join();
        check(gr && gr->ok() && gr->value().code == "factory.stop_file" && g.planted.sends == 0, "STOP ends the wait with nothing sent");
        fs::remove(q / "gate.lock");
    }

    // --- reply classes: malformed reply, usage limit, refusal
    {
        Drill d(root / "classes");
        d.consent(arm, 3);
        d.planted.answer = [](int n) {
            if (n == 1) return failed(FailureKind::MalformedResponse, "cli.malformed", "no result event");
            if (n == 2) return failed(FailureKind::Refusal, "cli.refused", "the request was refused");
            return failed(FailureKind::SpendLimit, "cli.usage_limit", "the subscription usage limit was reached");
        };
        RunOptions o;
        o.jobs = 1;
        auto r = d.go(arm, pool(3), o);
        auto s = cellStates(d.run).value();
        check(r.ok() && r.value().code == "factory.spend_refusal" && r.value().exitCode == 5 && d.planted.sends == 3,
              "a usage limit stops the run");
        check(s[0].cls == "malformed" && s[1].cls != "ok" && s[2].state != "replied", "malformed and refused replies are classed, never ok");
    }

    // --- MG-3656 amendment 002: the USD-eq cap. Settled receipts count their reported cost, everything else the worst case.
    {
        auto costly = [](double usd) {
            return [usd](int) {
                SendOutcome o = ok("SONG \"x\"\n");
                o.costUsdEq = usd;
                return o;
            };
        };
        auto planCapped = [&](Drill& d, int n, const std::string& cap, const std::string& worst) {
            RunOptions o;
            o.dryRun = true;
            o.caps = usdCaps(cap, worst).value();
            o.replanCaps = true;
            return d.go(arm, pool(n), o).value().planSha256;
        };
        RunOptions one;
        one.jobs = 1;

        check(!usdCaps("0", "1").ok() && !usdCaps("1", "").ok() && !usdCaps("", "1").ok() && !usdCaps("1", "2").ok() &&
                  !usdCaps("1e3", "1").ok() && !usdCaps("-3", "1").ok() && !usdCaps("200000", "1").ok() && !usdCaps(".5", ".5").ok() &&
                  usdCaps("2.5", "1").ok() && usdCaps("", "").value().isNull(),
              "cap options: both or neither, plain decimals above 0 and at most 100000, the worst case within the cap");
        check(usdCaps("1", "2").error().code == "factory.cap_usd", "a worst case above the cap: factory.cap_usd");

        // settled sends at 0.75 under a cap of 3 with a worst case of 1: three sends, the fourth refused before it starts
        Drill a(root / "cap-settled");
        (void)writeConsent(a.run, planCapped(a, 5, "3", "1"), a.clock, kTestProgramSha256);
        a.planted.answer = costly(0.75);
        auto ra = a.go(arm, pool(5), one);
        check(ra.ok() && ra.value().code == "factory.cap_usd" && ra.value().exitCode == 4 && a.planted.sends == 3 &&
                  !fs::exists(a.run / "cells" / "004" / "attempt-1"),
              "settled receipts count their reported cost: 3 sends, then factory.cap_usd (paused, exit 4), nothing more sent");
        const Json ar = readJson(a.run / "cells" / "001" / "attempt-1" / "record.json");
        check(ar["cost_usd_eq"].asDouble() == 0.75 && ar["budget"]["settled"].asBool(false), "the record holds cost_usd_eq and a settled receipt");
        check(ra.ok() && has(ra.value().message, "2.25") && has(readFile(a.run / "events.log"), "cap_usd"),
              "the pause names the spend so far and is logged");
        check(readJson(a.run / "consent.json")["caps"]["usd_eq"].asDouble() == 3, "the consent copies the approved cap");
        auto again = a.go(arm, pool(5), one);
        check(again.ok() && again.value().code == "factory.cap_usd" && a.planted.sends == 3, "resume re-checks: still paused, nothing sent");

        // an unsettled receipt counts at the worst case (cap 2.9, worst 1, cost 0.45: 4 sends, not 5)
        Drill u(root / "cap-unsettled");
        (void)writeConsent(u.run, planCapped(u, 6, "2.9", "1"), u.clock, kTestProgramSha256);
        u.planted.answer = costly(0.45);
        int calls = 0;
        u.usage = [&]() -> std::optional<UsageReading> {
            if (++calls == 2) return std::nullopt;  // the first send's after-send reading is missing
            return UsageReading{10.0, 20.0, u.clock, "cli-usage-text"};
        };
        auto ru1 = u.go(arm, pool(6), one);
        check(ru1.ok() && ru1.value().code == "factory.usage_unsettled" && u.planted.sends == 1, "the first receipt is unsettled");
        auto ru2 = u.go(arm, pool(6), one);
        check(ru2.ok() && ru2.value().code == "factory.cap_usd" && u.planted.sends == 4,
              "the unsettled send counts at the worst case: 4 sends in all, not 5");

        // a typed-in reading never settles: every such send counts at the worst case even with a tiny reported cost
        Drill t(root / "cap-typed");
        (void)writeConsent(t.run, planCapped(t, 4, "2", "1"), t.clock, kTestProgramSha256);
        t.planted.answer = costly(0.01);
        t.usage = nullptr;
        for (int i = 0; i < 2; ++i) {
            (void)writeUsage(t.run, 10, 20, t.clock);
            (void)t.go(arm, pool(4), one);
        }
        (void)writeUsage(t.run, 10, 20, t.clock);
        auto rt = t.go(arm, pool(4), one);
        check(t.planted.sends == 2 && rt.ok() && rt.value().code == "factory.cap_usd",
              "typed-in sends count at the worst case: 2 sends, then factory.cap_usd before the usage check");

        // a run naming another cap is refused; only plan re-pins it, and the old consent no longer covers the run
        RunOptions otherCap = one;
        otherCap.caps = usdCaps("5", "1").value();
        auto other = a.go(arm, pool(5), otherCap);
        check(!other.ok() && other.error().code == "factory.cap_usd" && a.planted.sends == 3, "a run with another cap: refused, nothing sent");
        const std::string newSha = planCapped(a, 5, "5", "1");
        check(readJson(a.run / "run.json")["caps"]["usd_eq"].asDouble() == 5 && has(readFile(a.run / "events.log"), "caps_replanned"),
              "factory plan re-pins the cap and logs it");
        auto stale = a.go(arm, pool(5), one);
        check(stale.ok() && stale.value().code == "consent.stale" && a.planted.sends == 3, "the old consent does not cover the new cap");
        (void)writeConsent(a.run, newSha, a.clock, kTestProgramSha256);
        auto more = a.go(arm, pool(5), one);
        check(more.ok() && more.value().state == "done" && a.planted.sends == 5, "with consent for the new cap the run finishes (2.25 + 1.5 <= 5)");

        // no cap: nothing pinned; a mock route (no budget receipt) counts every send at the worst case
        Drill n(root / "cap-none");
        n.consent(arm, 1);
        check(!readJson(n.run / "run.json").contains("caps") && !readJson(n.run / "consent.json").contains("caps"), "no cap: nothing pinned");
        Drill m(root / "cap-mock");
        m.planted.subscription = false;
        (void)planCapped(m, 4, "2", "1");
        m.planted.answer = costly(0);
        auto rm = m.go(arm, pool(4), one);
        check(rm.ok() && rm.value().code == "factory.cap_usd" && m.planted.sends == 2, "a route with no receipt counts at the worst case");
    }

    // --- MG-4833 (ruling 294): a file that guards money or an approval is never guessed: the next send is refused, the file is named
    {
        const auto refused = [](const Result<RunResult>& r, const Drill& d, int sends, const std::string& code, const std::string& file) {
            return !r.ok() && r.error().code == code && has(r.error().message, file) && has(r.error().message, "nothing was sent") && d.planted.sends == sends;
        };
        const auto recordOf = [](const Drill& d, int cell) { return d.run / "cells" / ("00" + std::to_string(cell)) / "attempt-1" / "record.json"; };
        RunOptions one;
        one.jobs = 1;
        RunOptions capped = one;
        capped.dryRun = true;
        capped.caps = usdCaps("3", "1").value();
        capped.replanCaps = true;
        const auto costly = [](int) {
            SendOutcome o = ok("SONG \"x\"\n");
            o.costUsdEq = 0.25;
            return o;
        };

        // row 1: a cap that is no amount above 0, or gone although the approval names it
        const std::vector<Json> badCaps = {Json("3"), Json("word"), Json(-3), Json(0), Json(), Json(200000)};
        for (std::size_t i = 0; i <= badCaps.size(); ++i) {
            const std::string tag = i < badCaps.size() ? badCaps[i].dump() : std::string("no caps at all");
            Drill d(root / ("guard-cap-" + std::to_string(i)));
            (void)writeConsent(d.run, d.go(arm, pool(3), capped).value().planSha256, d.clock, kTestProgramSha256);
            Json pin = readJson(d.run / "run.json");
            if (i < badCaps.size()) pin["caps"]["usd_eq"] = badCaps[i];
            else pin.mutObject().erase("caps");
            writeFile(d.run / "run.json", pin.dump(1) + "\n");
            const std::string before = readFile(d.run / "run.json");
            check(refused(d.go(arm, pool(3), one), d, 0, "factory.cap_unreadable", "run.json"), "a cap that does not read stops the run: " + tag);
            check(readFile(d.run / "run.json") == before, "the plan is not written over: " + tag);
            if (i < badCaps.size())
                check(writeConsent(d.run, planSha256(pin), d.clock, kTestProgramSha256).error().code == "factory.cap_unreadable",
                      "an unreadable cap cannot be approved: " + tag);
            // the way out: the person sets the cap again and approves the new plan
            const auto again = d.go(arm, pool(3), capped);
            check(again.ok() && writeConsent(d.run, again.value().planSha256, d.clock, kTestProgramSha256).ok() && d.go(arm, pool(3), one).ok() &&
                      d.planted.sends == 3, "with the cap set again the run goes on: " + tag);
        }

        // rows 2 and 3: a record that is missing, empty or damaged, or a session limit without a readable reset time
        struct Bad {
            const char* name;
            std::function<void(const fs::path&)> spoil;
        };
        const auto limitWith = [](const Json& resets) {
            return [resets](const fs::path& p) {
                Json r = readJson(p);
                r["limit"] = Json(JsonObject{{"kind", Json("session")}, {"resets_at", resets}});
                writeFile(p, r.dump());
            };
        };
        const auto fieldWith = [](const char* key, const Json& value) {
            return [key, value](const fs::path& p) {
                Json r = readJson(p);
                r[key] = value;
                writeFile(p, r.dump());
            };
        };
        const std::vector<Bad> bad = {
            {"missing", [](const fs::path& p) { fs::remove(p); }},
            {"empty", [](const fs::path& p) { writeFile(p, ""); }},
            {"cut", [](const fs::path& p) { writeFile(p, readFile(p).substr(0, 60)); }},
            {"newer", [](const fs::path& p) { Json r = readJson(p); r["schema"] = Json("mg.factory.attempt/9"); writeFile(p, r.dump()); }},
            {"reset as text", limitWith(Json("1800003600"))},
            {"reset negative", limitWith(Json(-5))},
            {"empty object", [](const fs::path& p) { writeFile(p, "{}"); }},
            {"cost as text", fieldWith("cost_usd_eq", Json("6"))},
            {"cost as a word", fieldWith("cost_usd_eq", Json("much"))},
            {"cost below 0", fieldWith("cost_usd_eq", Json(-6))},
            {"state as a number", fieldWith("state", Json(1))},
            {"code as a number", fieldWith("code", Json(1))},
        };
        for (std::size_t i = 0; i < bad.size(); ++i) {
            const std::string tag = bad[i].name;
            Drill d(root / ("guard-record-" + std::to_string(i)));
            const std::string sha = d.go(arm, pool(4), capped).value().planSha256;
            (void)writeConsent(d.run, sha, d.clock, kTestProgramSha256);
            d.planted.answer = costly;
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(4), first).ok() && d.planted.sends == 1, "one song is sent first: " + tag);
            bad[i].spoil(recordOf(d, 1));
            const std::string before = readFile(recordOf(d, 1));
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.record_unreadable", "record.json"), "a lost record stops the next start: " + tag);
            check(readFile(recordOf(d, 1)) == before, "the record is not written over: " + tag);
            const auto listed = [&] {
                const Json all = attention(d.run, d.clock).value();
                bool any = false;
                for (const auto& item : all["items"].asArray()) any = any || item["kind"].asString() == "record";
                return any;
            };
            check(listed(), "the needs-a-person list names it: " + tag);
            if (i < 3 || (i > 5 && i < 10)) check(spendSoFar(d.run, 1).usdEq == 1.0, "its cost counts at the worst case, never 0: " + tag);
            // the person approves again: recorded, and only then the run goes on (cap 3, worst 1)
            check(writeConsent(d.run, sha, d.clock, kTestProgramSha256).ok() && readJson(d.run / "consent.json")[kLostRecordsKey].size() == 1 &&
                      has(readFile(d.run / "events.log"), "record_lost_accepted"), "the decision is recorded: " + tag);
            check(!listed(), "the list no longer names what the person decided: " + tag);
            check(d.go(arm, pool(4), one).ok() && d.planted.sends == 4 && readFile(recordOf(d, 1)) == before,
                  "after the decision the open songs go on and the lost one is not sent again: " + tag);
            // the decision never lifts the rerun: nobody knows how this song ended, or what it cost
            RunOptions again = one;
            again.rerunCell = 1;
            check(refused(d.go(arm, pool(4), again), d, 4, "factory.safety_stop_unknown", "record.json"), "no rerun of a lost record, also approved: " + tag);
            if (const auto states = cellStates(d.run); i < 4 || i == 6 || i > 9)
                check(states.ok() && states.value()[0].cls == "uncertain" && states.value()[0].notSentAgain && !has(states.value()[0].nextAction, "rerun"),
                      "it is uncertain, never done: " + tag);
            // a second record lost later is not covered by that decision
            fs::remove(recordOf(d, 2));
            check(refused(d.go(arm, pool(4), one), d, 4, "factory.record_unreadable", "record.json"), "another lost record asks again: " + tag);
        }

        {  // a runner at work: what it is just writing is not lost, and a second start is one too many
            Drill d(root / "guard-runner-at-work");
            d.consent(arm, 4);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(4), first).ok() && d.planted.sends == 1, "one song is sent first, a runner at work");
            check(takeRunnerLock(d.run, d.clock).ok(), "a runner holds the folder");
            // The record is away at the first look and back 30 ms later, as while a runner writes it. A machine under load may be too slow
            // for one try, so 3 of at most 20 tries must find it; one look alone finds it in none.
            const fs::path away = d.run / "record.away";
            int found = 0, tries = 0;
            for (; found < 3 && tries < 20; ++tries) {
                fs::rename(recordOf(d, 1), away);
                std::atomic<bool> looking{false};
                std::thread writer([&] {
                    while (!looking) std::this_thread::yield();
                    std::this_thread::sleep_for(std::chrono::milliseconds(30));
                    fs::rename(away, recordOf(d, 1));
                });
                looking = true;
                found += lostRecords(d.run).empty() ? 1 : 0;
                writer.join();
            }
            check(found == 3, "a record that is just being written is not lost: found in " + std::to_string(found) + " of " + std::to_string(tries) + " tries");
            fs::remove(recordOf(d, 1));  // lost for good, but the runner is alive
            RunOptions again = one;
            again.rerunCell = 1;
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.runner_busy", "holds this run"), "a second start is refused as one too many");
            check(refused(d.go(arm, pool(4), again), d, 1, "factory.runner_busy", "holds this run"), "also a rerun");
            releaseRunnerLock(d.run);
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.record_unreadable", "record.json"), "after the runner the lost record is named");
            // The lock of a runner that was killed hides nothing: on this computer at once, on another one when its last sign is too old.
            check(takeRunnerLock(d.run, d.clock).ok(), "a runner holds the folder again");
            Json lock = readJson(d.run / "runner.lock");
            lock["pid"] = Json(999999991);
            writeFile(d.run / "runner.lock", lock.dump());
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.record_unreadable", "record.json"), "a killed runner's lock hides no lost record");
            lock["host"] = Json("another-host");
            writeFile(d.run / "runner.lock", lock.dump());
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.runner_busy", "another-host"), "a runner on another computer may be alive");
            d.clock += 3600;
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.record_unreadable", "record.json"), "without a sign of it for an hour the lost record is named");
        }

        // MG-4833 B1: the folder of all songs, or of one song, is gone; events.log still says that a song was sent
        for (const int which : {0, 1, 2}) {
            const std::string tag = which == 0 ? "every folder" : which == 1 ? "one folder" : "one attempt";
            Drill d(root / ("guard-folder-" + std::to_string(which)));
            const std::string sha = d.go(arm, pool(4), capped).value().planSha256;
            (void)writeConsent(d.run, sha, d.clock, kTestProgramSha256);
            d.planted.answer = costly;
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(4), first).ok() && d.planted.sends == 1, "one song is sent first: " + tag);
            const fs::path songDir = recordOf(d, 1).parent_path().parent_path();
            fs::remove_all(which == 0 ? songDir.parent_path() : which == 1 ? songDir : recordOf(d, 1).parent_path(), ec);
            check(refused(d.go(arm, pool(4), one), d, 1, "factory.record_unreadable", "record.json"), "a song without its folder stops the next start: " + tag);
            check(spendSoFar(d.run, 1).usdEq == 1.0 && startedSends(d.run) == 1, "it counts as sent, at the worst case: " + tag);
            const auto states = cellStates(d.run);
            check(states.ok() && states.value()[0].attempt == 1 && states.value()[0].cls == "uncertain" && states.value()[1].attempt == 0,
                  "it is uncertain and the others are open: " + tag);
            check(has(states.value()[0].nextAction, "check the account") && has(states.value()[0].nextAction, "new plan") && has(states.value()[0].nextAction, "reply.txt") &&
                      !has(states.value()[0].nextAction, "rerun"), "the way out is a new plan, not a rerun: " + tag);
            const auto plan = d.go(arm, pool(4), capped);
            check(plan.ok() && plan.value().planSha256 == sha && has(plan.value().cell1Text, "a funk song number 1"), "the plan can be read again: " + tag);
            check(writeConsent(d.run, sha, d.clock, kTestProgramSha256).ok() && readJson(d.run / "consent.json")[kLostRecordsKey].size() == 1 &&
                      d.go(arm, pool(4), one).ok() && d.planted.sends == 4 && !fs::exists(recordOf(d, 1)),
                  "after the decision the open songs go on and this one is not sent again: " + tag);
            check(readFile(songDir.parent_path() / "002" / "request.txt") == cellRequestText(pool(4)[1]).value(), "a sent song has its request file again: " + tag);
            const auto last = d.go(arm, pool(4), one);
            check(last.ok() && has(last.value().message, "1 without a record: not sent again in this plan") && !has(last.value().message, "rerun"),
                  "the run's last line names no rerun for it: " + tag);
        }
        for (const bool gone : {true, false}) {  // the plan itself: named, and no advice that sends every song again
            const std::string tag = gone ? "is missing" : "can't be read";
            Drill d(root / (gone ? "guard-plan-gone" : "guard-plan-damaged"));
            d.consent(arm, 2);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(2), first).ok() && d.planted.sends == 1, "one song is sent first: the plan " + tag);
            if (gone) fs::remove(d.run / "run.json");
            else writeFile(d.run / "run.json", "{\"cells\"");
            const auto next = d.go(arm, pool(2), one);
            check(refused(next, d, 1, "factory.mixed", "run.json") && has(next.error().message, tag) && has(next.error().message, "only for the songs you still need"),
                  "the lost plan is named: it " + tag);
            if (!gone) continue;
            for (const char* sign : {"events.log", "runner.epoch"}) fs::remove(d.run / sign, ec);  // only the attempt's folder is left
            check(refused(d.go(arm, pool(2), one), d, 1, "factory.mixed", "run.json"), "the lost plan is named by the folder of an attempt alone");
        }
        {  // the list of the started songs is there but can't be read
            Drill d(root / "guard-events");
            d.consent(arm, 2);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(2), first).ok() && d.planted.sends == 1, "one song is sent first");
            fs::remove(d.run / "events.log");
            fs::create_directory(d.run / "events.log");
            check(refused(d.go(arm, pool(2), one), d, 1, "factory.record_unreadable", "events.log"), "an unreadable events.log stops the next start");
            d.consent(arm, 2);
            (void)d.go(arm, pool(2), one);
            check(d.planted.sends == 1, "and also after the decision a song without a folder is not sent on a guess");
        }
        // ruling 349: events.log is gone, but the folder of a song, or only runner.epoch, shows that the run was started
        for (const bool folder : {true, false}) {
            const std::string tag = folder ? "the song's folder is there" : "only runner.epoch is left";
            Drill d(root / (folder ? "guard-log-gone" : "guard-log-epoch"));
            d.consent(arm, 3);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(3), first).ok() && d.planted.sends == 1 && fs::exists(d.run / "runner.epoch"), "one song is sent first: " + tag);
            fs::remove(d.run / "events.log");
            if (folder) fs::remove(d.run / "runner.epoch");
            else fs::remove_all(d.run / "cells", ec);
            check(refused(d.go(arm, pool(3), one), d, 1, "factory.record_unreadable", "events.log") && !fs::exists(d.run / "events.log"),
                  "a lost events.log stops the next start and no new one is begun: " + tag);
            check(startedSends(d.run) == 3, "every song may have been sent: " + tag);
            for (int again = 0; again < 2; ++again) {  // the new log says that the earlier one is lost, also after a second approval
                d.consent(arm, 3);
                check(d.go(arm, pool(3), one).ok() && d.planted.sends == 1, "after the decision no song without a folder is sent: " + tag);
            }
            RunOptions rerun = one;
            rerun.rerunCell = 1;
            check(refused(d.go(arm, pool(3), rerun), d, 1, "factory.safety_stop_unknown", folder ? "events.log" : "record.json"), "and no song is sent again: " + tag);
        }
        {  // a start line without a song beyond the songs that have a folder: a second attempt was sent, of a song that nobody can tell
            Drill d(root / "guard-line-beyond");
            (void)writeConsent(d.run, d.go(arm, pool(1), capped).value().planSha256, d.clock, kTestProgramSha256);
            d.planted.answer = costly;
            check(d.go(arm, pool(1), one).ok() && d.planted.sends == 1 && spendSoFar(d.run, 1).usdEq == 0.25, "one song is sent first");
            writeFile(d.run / "events.log", readFile(d.run / "events.log") + "2027-01-15T08:00:00Z\tstart\t#\t2\tsending\t\n");
            check(spendSoFar(d.run, 1).usdEq == 1.25 && startedSends(d.run) == 2, "the unnamed send counts at the worst case");
            RunOptions rerun = one;
            rerun.rerunCell = 1;
            check(refused(d.go(arm, pool(1), rerun), d, 1, "factory.safety_stop_unknown", "events.log"), "no rerun while a send names no song");
            d.consent(arm, 1);
            check(refused(d.go(arm, pool(1), rerun), d, 1, "factory.safety_stop_unknown", "events.log"), "also not after a new approval");
        }
        {  // the folder of a song that can't be listed counts at the worst case, never 0
            Drill d(root / "guard-folder-closed");
            (void)writeConsent(d.run, d.go(arm, pool(2), capped).value().planSha256, d.clock, kTestProgramSha256);
            d.planted.answer = costly;
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(2), first).ok() && d.planted.sends == 1, "one song is sent first");
            const fs::path songDir = recordOf(d, 1).parent_path().parent_path();
            const bool denied = denyListing(songDir, true);
            std::error_code closed;
            fs::directory_iterator probe(songDir, closed);
            if (!denied || !closed) {
                std::printf("guard-folder-closed: SKIPPED (the folder can still be listed here)\n");
            } else {
                check(spendSoFar(d.run, 1).usdEq == 1.0 && startedSends(d.run) == 1 && lastStartedAttempt(d.run, 1) == 1, "a closed song folder counts at the worst case");
                check(refused(d.go(arm, pool(2), one), d, 1, "factory.record_unreadable", "001"), "a closed song folder stops the next start");
            }
            (void)denyListing(songDir, false);
        }
        {  // only the request of a song that is sent now has to be as planned
            Drill d(root / "guard-request");
            d.consent(arm, 3);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(3), first).ok() && d.planted.sends == 1, "one song is sent first");
            const fs::path cells = d.run / "cells";
            writeFile(cells / "003" / "request.txt", "changed");
            check(refused(d.go(arm, pool(3), one), d, 1, "factory.request_changed", "request.txt") && readFile(cells / "003" / "request.txt") == "changed",
                  "a changed request is named and never sent");
            writeFile(cells / "001" / "request.txt", "changed");
            fs::remove(cells / "003" / "request.txt");
            check(d.go(arm, pool(3), one).ok() && d.planted.sends == 3 && readFile(cells / "003" / "request.txt") == cellRequestText(pool(3)[2]).value(),
                  "a missing one is taken from the song list again; the one of a song that was sent stops nothing");
        }
        // a damaged line: each case spoils events.log after song 1 was sent
        struct Line {
            const char* name;
            std::string from, to;  // in the start line of song 1
            bool folderGone;       // the folder of song 1, and its other lines
            int sends;             // after the next start, without a new decision
            int afterDecision;
        };
        const std::vector<Line> lineCases = {
            {"song readable", "start\t1\t1\t", "st#rt\t1\t1\t", true, 1, 3},       // only song 1 is uncertain
            {"attempt lost", "start\t1\t1\tsending", "start\t1\t", true, 1, 3},
            {"song lost", "start\t1\t1\t", "start\t#\t1\t", true, 1, 1},           // it may be any song without a folder
            {"zero bytes", "start\t1\t1\tsending", std::string(8, '\0'), true, 1, 1},
            {"song lost, folder there", "start\t1\t1\t", "start\t#\t1\t", false, 3, 3},  // the folder explains the line
            {"another event cut off", "", "", false, 3, 3},
        };
        for (std::size_t i = 0; i < lineCases.size(); ++i) {
            const Line& c = lineCases[i];
            const std::string tag = c.name;
            Drill d(root / ("guard-line-" + std::to_string(i)));
            d.consent(arm, 3);
            RunOptions first = one;
            first.onlyCell = 1;
            check(d.go(arm, pool(3), first).ok() && d.planted.sends == 1, "one song is sent first: " + tag);
            std::istringstream lines(readFile(d.run / "events.log"));
            std::string log;
            bool spoiled = c.from.empty();
            for (std::string line; std::getline(lines, line);) {
                const auto at = c.from.empty() ? std::string::npos : line.find(c.from);
                if (at != std::string::npos) line.replace(at, c.from.size(), c.to), spoiled = true;
                else if (c.folderGone && has(line, "\t1\t1\t")) continue;  // nothing else names the song
                log += line + "\n";
            }
            if (c.from.empty()) log += "2026-12-25T21:44:35Z\tfirst_ou";  // the next event is written right behind it
            check(spoiled, "precondition: the line is there: " + tag);
            writeFile(d.run / "events.log", log);
            if (c.folderGone) fs::remove_all(recordOf(d, 1).parent_path().parent_path(), ec);
            const auto next = d.go(arm, pool(3), one);
            check(d.planted.sends == c.sends && next.ok() == (c.sends == 3), "the next start: " + tag);
            if (next.ok()) continue;
            check(next.error().code == "factory.record_unreadable" && has(next.error().message, "new plan") && !has(next.error().message, "rerun"),
                  "it stops and says what helps: " + tag);
            d.consent(arm, 3);
            (void)d.go(arm, pool(3), one);
            check(d.planted.sends == c.afterDecision && !fs::exists(recordOf(d, 1)), "after the decision song 1 is not sent again: " + tag);
        }

        // row 4: without its record nobody knows whether the safety check stopped the song: factory rerun sends nothing, also approved
        for (const bool gone : {true, false}) {
            const std::string tag = gone ? "missing" : "damaged";
            Drill d(root / ("guard-safety-" + tag));
            d.consent(arm, 1);
            check(d.go(arm, pool(1), one).ok() && d.planted.sends == 1, "the song is sent once: " + tag);
            if (gone) fs::remove(recordOf(d, 1));
            else writeFile(recordOf(d, 1), "{\"schema\"");
            RunOptions again = one;
            again.rerunCell = 1;
            check(refused(d.go(arm, pool(1), again), d, 1, "factory.safety_stop_unknown", "record.json"), "no rerun without its record: " + tag);
            d.consent(arm, 1);
            check(refused(d.go(arm, pool(1), again), d, 1, "factory.safety_stop_unknown", "record.json"), "also not after a new approval: " + tag);
        }
        {  // an older name of a stop is decided by the stream: a stream that is gone decides nothing
            Drill d(root / "guard-safety-stream");
            d.consent(arm, 1);
            (void)d.go(arm, pool(1), one);
            Json old = readJson(recordOf(d, 1));
            old["code"] = Json("cli.error_result");
            old["state"] = Json("failed");
            writeFile(recordOf(d, 1), old.dump());
            RunOptions again = one;
            again.rerunCell = 1;
            check(refused(d.go(arm, pool(1), again), d, 1, "factory.safety_stop_unknown", "stream.jsonl"), "no rerun without the stream");
        }

        // row 5: a release counts only when it reads and names who released it
        for (const char* text : {"", "{\"author\":", "{}", "{\"author\":7,\"released_at\":1800000000}", "{\"author\":\"Ann\"}"}) {
            Drill d(root / "guard-release");
            RunOptions pilot = one;
            pilot.pilot = 1;
            pilot.dryRun = true;
            (void)writeConsent(d.run, d.go(arm, pool(3), pilot).value().planSha256, d.clock, kTestProgramSha256);
            pilot.dryRun = false;
            check(d.go(arm, pool(3), pilot).ok() && d.planted.sends == 1, "only the pilot is sent");
            writeFile(d.run / "release.json", text);
            check(refused(d.go(arm, pool(3), pilot), d, 1, "factory.release_unreadable", "release.json"), std::string("the batch stays held: ") + text);
            check(readFile(d.run / "release.json") == text, "the release is not written over by a run");
            const auto listed = [&] {  // FR-016
                const Json all = attention(d.run, d.clock).value();
                bool any = false;
                for (const auto& item : all["items"].asArray())
                    any = any || (item["kind"].asString() == "release" && has(item.dump(), "release.json") && has(item.dump(), "factory release"));
                return any;
            };
            check(listed(), std::string("the needs-a-person list names the release: ") + text);
            check(releaseRun(d.run, "Ann", d.clock).ok() && releasedBy(d.run).value() == "Ann" &&
                      readFile(d.run / "release.json.unreadable-1") == text && has(readFile(d.run / "release.json.decisions.jsonl"), "release_again"),
                  "the person releases again: the old file is kept, the decision recorded");
            check(!listed(), "the list no longer names the release");
            check(d.go(arm, pool(3), pilot).ok() && d.planted.sends == 3, "then the rest is sent");
            check(releaseRun(d.run, "Bob", d.clock).error().code == "factory.release" && releasedBy(d.run).value() == "Ann", "a good release stays");
            fs::remove_all(d.run, ec);
        }
    }

    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_drills_check: OK\n");
    return failures == 0 ? 0 : 1;
}
