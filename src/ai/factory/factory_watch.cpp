// MG-3669: one runner per run folder (runner.lock with a heartbeat), restart recovery (a send left without an outcome
// becomes uncertain, never resent), events.log, status.tsv, `factory watch` with its stall alarm and the needs-a-person
// list. Spec: specs/3669-mg-3669-factory-watch. Nothing here sends, resends, releases or approves anything.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::mutex& fileMutex() {
    static std::mutex m;
    return m;
}

std::mutex& lockMutex() {  // runner.lock only, so that its waits hold up no log line; only takeRunnerLock may wait for a held file with it (up to 2.5 s)
    static std::mutex m;
    return m;
}

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}
Status saveJson(const fs::path& p, const Json& j) { return platform::saveAtomic(p, j.dump(1) + "\n"); }

std::string iso(std::int64_t t) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(t));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

std::string cellFolderName(int n) {
    std::string s = std::to_string(n);
    return std::string(s.size() < 3 ? 3 - s.size() : 0, '0') + s;
}
fs::path attemptDir(const fs::path& run, int n, int k) {
    return run / "cells" / cellFolderName(n) / ("attempt-" + std::to_string(k));
}

std::string thisHost() {
    for (const char* name : {"COMPUTERNAME", "HOSTNAME"})
        if (auto v = platform::getEnv(name); v && !v->empty()) return *v;
    return "unknown";
}

std::string clean(std::string s) {  // one TSV field
    for (char& c : s)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return s;
}

bool holderAlive(const Json& lock, std::int64_t now, const Liveness& live) {
    const std::string host = live.host.empty() ? thisHost() : live.host;
    const bool fresh = now - lock["heartbeat_at"].asInt(0) <= kTakeoverSeconds;
    if (!fresh) return false;
    if (lock["host"].asString() != host) return true;  // another host: only the heartbeat age frees it
    const long long pid = lock["pid"].asInt(0);
    const std::string start = lock["start_time"].asString();
    if (live.alive) return live.alive(pid, start);
    const auto t = platform::processStartTime(pid);
    return t && *t == start;
}

// Newest attempt start or end, the runner's start, or the plan time when nothing ran yet.
std::int64_t lastProgress(const fs::path& run, const std::vector<CellState>& cells) {
    std::int64_t last = 0;
    for (const auto& c : cells)
        for (int k = 1; k <= c.attempt; ++k)
            if (auto r = loadJson(attemptDir(run, c.number, k) / "record.json")) {
                last = std::max(last, (*r)["started_at"].asInt(0));
                last = std::max(last, (*r)["ended_at"].asInt(0));
            }
    if (auto l = loadJson(run / "runner.lock")) last = std::max(last, (*l)["started_at"].asInt(0));
    if (auto st = loadJson(run / "status.json")) last = std::max(last, (*st)["started_at"].asInt(0));
    return last;
}

bool saysHeld(const Error& e) { return e.message.find(platform::kHeldText) != std::string::npos; }

// The codes of checkRunnerLock for a lock that can't be read.
Result<Json> readLock(const fs::path& run) {
    using R = Result<Json>;
    const fs::path p = run / "runner.lock";
    auto t = platform::readLimited(p, std::size_t{1} << 20);
    if (!t.ok()) {
        std::error_code ec;
        if (t.error().code == "io.not_found" && !fs::exists(p, ec) && !ec) return R::fail("factory.runner_lost", "runner.lock is gone");
        return R::fail(saysHeld(t.error()) ? "factory.lock_held" : "factory.lock_unreadable", t.error().message);
    }
    auto j = Json::parse(t.value());
    return j.ok() && j.value().isObject() ? std::move(j) : R::fail("factory.lock_unreadable", "runner.lock is damaged");
}

Status lockIsOurs(const Result<Json>& lock, const std::string& owner) {
    if (!lock.ok()) return Status(lock.error());
    if (owner.empty())
        return lock.value()["pid"].asInt() == platform::currentProcessId() ? okStatus() : Status::fail("factory.runner_lost", "the lock is not ours");
    return lock.value()["owner"].asString() == owner
               ? okStatus()
               : Status::fail("factory.runner_superseded", "another runner took the lock over; this runner sends nothing more");
}

bool removeWhenFree(const fs::path& p) {
    std::error_code ec;
    return platform::tryWhileHeld({p}, [&] {
        fs::remove(p, ec);
        return !ec;
    });
}

// runner.lock.claim: a folder made in one step while the lock is checked and written. It holds an empty file with its maker's token as
// the name, so nobody gives back the claim of another one. MG-3675 FR-001: one left behind is taken by renaming it to a name of its own;
// only one rename of the same path succeeds, so two runners can never both remove it and make their own.
class Claim {
public:
    Claim(const fs::path& run, const std::string& token) : folder_(run / "runner.lock.claim"), mark_(folder_ / token) {
        std::error_code ec;
        bool made = fs::create_directory(folder_, ec);
        if (!made) {
            const auto age = fs::last_write_time(folder_, ec);
            if (ec || fs::file_time_type::clock::now() - age <= std::chrono::seconds(kTakeoverSeconds)) return;
            const fs::path old = run / ("runner.lock.claim.stale-" + token);
            fs::rename(folder_, old, ec);
            if (ec) return;
            made = fs::create_directory(folder_, ec);
            fs::remove_all(old, ec);
        }
        if (!made) return;
        mine_ = static_cast<bool>(std::ofstream(mark_));
        if (!mine_) fs::remove(folder_, ec);
    }
    Claim(const Claim&) = delete;
    Claim& operator=(const Claim&) = delete;
    ~Claim() {
        const platform::HeldFileWait brief(std::chrono::milliseconds(500));
        if (mine_ && ours() && removeWhenFree(mark_)) (void)removeWhenFree(folder_);  // another one's isn't empty
    }
    bool ours() const {
        std::error_code ec;
        return mine_ && fs::exists(mark_, ec);
    }

private:
    fs::path folder_, mark_;
    bool mine_ = false;
};

Status busyWith(const fs::path& run, const Result<Json>& lock) {
    if (!lock.ok() && lock.error().code == "factory.lock_held")
        return Status::fail("factory.runner_busy", pathToUtf8((run / "runner.lock").make_preferred()) +
                                                       " can't be opened now, because another program has it open; nothing was sent. Start the run again when the file is free.");
    if (!lock.ok()) return Status::fail("factory.runner_busy", "runner.lock cannot be read; check that no runner is alive, then remove it");
    return Status::fail("factory.runner_busy", "runner " + std::to_string(lock.value()["pid"].asInt()) + " on " + lock.value()["host"].asString() +
                                                   " holds this run; nothing was sent");
}

// One try, without any wait.
Status renewOnce(const fs::path& run, std::int64_t now, const std::string& owner, std::int64_t age) {
    std::lock_guard<std::mutex> lock(lockMutex());
    const platform::HeldFileWait noWait(std::chrono::milliseconds(0));
    auto l = readLock(run);
    if (auto s = lockIsOurs(l, owner); !s.ok()) return s;
    std::optional<Claim> claim;
    if (const std::int64_t known = now - l.value()["heartbeat_at"].asInt(0); age >= kLockStartSeconds || known >= kLockStartSeconds || known < 0) {
        claim.emplace(run, owner.empty() ? std::to_string(platform::currentProcessId()) : owner);
        if (claim->ours()) l = readLock(run);
        if (auto s = lockIsOurs(l, owner); !s.ok()) return s;
        if (!claim->ours()) return Status::fail("factory.lock_claimed", "another runner is taking this run folder's lock now");
    }
    l.value()["heartbeat_at"] = Json(now);
    const Status s = saveJson(run / "runner.lock", l.value());
    return s.ok() || !saysHeld(s.error()) ? s : Status::fail("factory.lock_held", s.error().message);
}

bool needsPerson(const std::string& state) {
    return state == "held" || state == "uncertain" || state == "refused" || state == "failed" || state == "incomplete";  // MG-3386
}

}  // namespace

Result<Json> takeRunnerLock(const fs::path& runDir, std::int64_t now, const Liveness& live, std::string* ownerOut) {
    std::lock_guard<std::mutex> lock(lockMutex());
    const fs::path p = runDir / "runner.lock";
    const long long pid = platform::currentProcessId();
    static std::atomic<std::uint64_t> takes{0};
    const std::string owner = std::to_string(pid) + "-" +
                              std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
                              std::to_string(++takes);
    const Claim claim(runDir, owner);
    if (!claim.ours())
        return Result<Json>::fail("factory.runner_busy", "another runner is taking this run folder's lock now; nothing was sent");
    Json takeover;
    std::int64_t epoch = 0;
    if (const auto old = readLock(runDir); old.ok() || old.error().code != "factory.runner_lost") {
        if (!old.ok() || holderAlive(old.value(), now, live)) return Result<Json>(busyWith(runDir, old).error());
        const Json& before = old.value();
        const bool fresh = now - before["heartbeat_at"].asInt(0) <= kTakeoverSeconds;
        epoch = before["epoch"].asInt(0);
        takeover = Json(JsonObject{{"old_pid", before["pid"]}, {"old_host", before["host"]}, {"old_epoch", Json(epoch)},
                                   {"reason", Json(fresh ? "not_alive" : "heartbeat_old")}});
    } else if (auto last = loadJson(runDir / "runner.epoch")) {
        epoch = (*last)["epoch"].asInt(0);  // the lock was released: epochs still only rise
    }
    Json mine(JsonObject{{"pid", Json(static_cast<std::int64_t>(pid))},
                         {"start_time", Json(platform::processStartTime(pid).value_or(""))},
                         {"host", Json(live.host.empty() ? thisHost() : live.host)},
                         {"started_at", Json(now)}, {"heartbeat_at", Json(now)},
                         {"owner", Json(owner)}, {"epoch", Json(epoch + 1)}});
    if (auto s = saveJson(p, mine); !s.ok()) return Result<Json>(s.error());
    (void)saveJson(runDir / "runner.epoch", Json(JsonObject{{"epoch", Json(epoch + 1)}}));
    auto back = loadJson(p);  // FR-001: proceed only when the lock on disk is ours
    if (!back || (*back)["owner"].asString() != owner)
        return Result<Json>::fail("factory.runner_busy", "another runner wrote runner.lock at the same time; nothing was sent");
    if (ownerOut) *ownerOut = owner;
    if (takeover.isNull()) takeover = Json(JsonObject{{"reason", Json("")}});
    takeover["epoch"] = Json(epoch + 1);
    return takeover;
}

Status checkRunnerLock(const fs::path& runDir, const std::string& owner) { return lockIsOurs(readLock(runDir), owner); }

Status heartbeatRunnerLock(const fs::path& runDir, std::int64_t now, const std::string& owner, std::int64_t age) {
    Status s = okStatus();
    (void)platform::tryWhileHeld({runDir / "runner.lock"}, [&] {
        s = renewOnce(runDir, now, owner, age);
        return s.ok() || s.error().code != "factory.lock_held";
    });
    return s;
}

void releaseRunnerLock(const fs::path& runDir, const std::string& owner) {
    const fs::path p = runDir / "runner.lock";
    (void)platform::tryWhileHeld({p}, [&] {  // the name is read again before every try: after a wait the lock can be another runner's
        std::lock_guard<std::mutex> lock(lockMutex());
        const platform::HeldFileWait noWait(std::chrono::milliseconds(0));
        const auto s = lockIsOurs(readLock(runDir), owner);
        if (!s.ok()) return s.error().code != "factory.lock_held";
        std::error_code ec;
        fs::remove(p, ec);
        return !ec;
    });
}

Status runnerBusy(const fs::path& runDir, std::int64_t now, const Liveness& live) {
    const auto l = readLock(runDir);
    if (l.ok() ? !holderAlive(l.value(), now, live) : l.error().code == "factory.runner_lost") return okStatus();
    return busyWith(runDir, l);
}

std::optional<bool> runnerAlive(const fs::path& runDir, std::int64_t now, const Liveness& live) {
    const auto l = readLock(runDir);
    if (!l.ok() && l.error().code == "factory.runner_lost") return std::nullopt;
    return !l.ok() || holderAlive(l.value(), now, live);  // unreadable: treated as held, never silently freed
}

SongGroups songGroups(const fs::path& runDir, std::int64_t now, const Liveness& live, const std::string& owner) {
    SongGroups busy;
    busy.inUse = true;
    std::lock_guard<std::mutex> lock(lockMutex());
    if (!owner.empty()) {  // the run that is going; if it lost its lock, another one may send meanwhile
        if (!lockIsOurs(readLock(runDir), owner).ok()) return busy;
        const SongGroups own = songGroupsNow(runDir, true);
        return lockIsOurs(readLock(runDir), owner).ok() ? own : busy;
    }
    // Every run needs this claim before it can write runner.lock. runner.lock itself isn't taken: that would leave runner.epoch in a folder
    // that was never run.
    const Claim claim(runDir, "list-" + std::to_string(platform::currentProcessId()) + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!claim.ours()) return busy;
    const auto held = readLock(runDir);
    if (held.ok() ? holderAlive(held.value(), now, live) : held.error().code != "factory.runner_lost") return busy;
    const SongGroups out = songGroupsNow(runDir, false);
    return claim.ours() ? out : busy;
}

Status moveApprovalAside(const fs::path& runDir, bool oldDisk) {
    const fs::path yes = runDir / "consent.json";
    platform::SaveOptions disk;
    disk.noHardLink = disk.noExclusiveRename = oldDisk;
    for (int n = 1; n < 1000; ++n) {
        const fs::path aside = runDir / ("consent.before-taken-over-" + std::to_string(n) + ".json");
        Status s = platform::placeNewFile(yes, aside, disk);
        if (!s.ok() && s.error().code == "io.no_exclusive_rename") {
            const auto bytes = platform::readLimited(yes, std::size_t{1} << 20);
            if (!bytes.ok()) return Status(bytes.error());
            s = platform::writeFileIfNew(aside, bytes.value());
            if (s.ok()) {
                const auto copy = platform::readLimited(aside, std::size_t{1} << 20);
                if (!copy.ok() || copy.value() != bytes.value()) return Status::fail("io.write", "its copy " + pathToUtf8(aside) + " is not whole");
                if (!removeWhenFree(yes)) return Status::fail("io.open", "it can't be removed now");
            }
        }
        if (s.ok() || s.error().code == "io.folder_flush") return okStatus();  // it has its new name
        if (s.error().code != "io.exists") return s;
    }
    return Status::fail("io.exists", "too many are kept there already");
}

Status takeOver(const fs::path& newRun, const Json& pin, bool approvedBefore, std::int64_t now, const Liveness& live) {
    const auto no = [](const std::string& why) { return Status::fail("factory.unsent_from", why); };
    const Json from = pin["taken_from"];
    const fs::path old = pathFromUtf8(from["run"].asString()), file = old / kTakenOverFile;
    const std::string shown = from["run"].asString(), kNotApproved = "; this plan is not approved";
    const std::string kNotThatFolder = shown + " isn't the run folder that these songs were taken from, or it is gone" + kNotApproved;
    std::error_code gonec;
    if (approvedBefore && !fs::exists(old, gonec) && !gonec) return okStatus();  // it was closed at that approval, and nothing can start there
    const auto was = loadJson(old / "run.json");
    if (!was) return no(kNotThatFolder);
    const auto id = loadJson(newRun / kRunIdFile);
    const std::string runId = id ? (*id)["run_id"].asString() : std::string();
    const std::string here = fullPlace(newRun), sha = planSha256(pin);
    if (here.empty()) return no("the full path of the new run folder can't be read" + kNotApproved);
    // Known by the folder, not by the plan's check sum: that one changes with the cap (`factory plan --cap-usd-eq`).
    const auto isMine = [&](const TakenOver::Plan& p) { return isPlanOf(p, newRun); };
    // All in place already: nothing is written, not even the claim, so a folder that can only be read doesn't stop a renewal.
    std::error_code there;
    if (const TakenOver now_ = takenOver(old); !now_.unreadable && loadJson(old / kTakenOverCopy) == std::optional<Json>(now_.note) && !fs::exists(old / "consent.json", there) && !there) {
        const auto p = std::find_if(now_.plans.begin(), now_.plans.end(), isMine);
        const std::vector<int> taken = p == now_.plans.end() || p->run != here || p->planSha256 != sha ? std::vector<int>() : songGroupsNow(old, false).taken;
        const auto wanted = from["songs"].asArray();
        if (!taken.empty() && std::all_of(wanted.begin(), wanted.end(), [&](const Json& x) { return std::count(taken.begin(), taken.end(), static_cast<int>(x.asInt())) > 0; })) return okStatus();
    }

    std::lock_guard<std::mutex> lock(lockMutex());
    const std::string busy = shown + " is in use now, or its lock can't be read. Try again when that run has ended; nothing was written" + kNotApproved;
    const Claim claim(old, "take-" + std::to_string(platform::currentProcessId()) + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!claim.ours()) return no(busy);
    const auto held = readLock(old);
    if (held.ok() ? holderAlive(held.value(), now, live) : held.error().code != "factory.runner_lost") return no(busy);
    const TakenOver note = takenOver(old);
    if (note.unreadable)
        return no(pathToUtf8(fs::path(file).make_preferred()) + " can't be read" + kNotApproved + ". Put back its copy, " + pathToUtf8((old / kTakenOverCopy).make_preferred()));
    const auto entry = std::find_if(note.plans.begin(), note.plans.end(), isMine);
    const bool mine = entry != note.plans.end();
    const auto oldId = loadJson(old / kRunIdFile);
    const std::string fromId = from["run_id"].asString();
    if (!mine && ((*was)["pool_sha256"].asString() != pin["pool_sha256"].asString() || planSha256(*was) != from["plan_sha256"].asString() ||
                  (!fromId.empty() && (!oldId || (*oldId)["run_id"].asString() != fromId))))
        return no(kNotThatFolder);
    const SongGroups groups = songGroupsNow(old, false);
    std::vector<int> gone, others;
    std::string other, hint;
    for (const auto& s : from["songs"].asArray()) {
        const int song = static_cast<int>(s.asInt());
        const auto p = std::find_if(note.plans.begin(), note.plans.end(), [&](const auto& x) { return std::count(x.songs.begin(), x.songs.end(), song) > 0 && !isMine(x); });
        const std::vector<int>& free = mine ? groups.taken : groups.unsent;
        if (p != note.plans.end()) others.push_back(song), other = p->run, hint = planHint(*p);
        else if (!std::count(free.begin(), free.end(), song)) gone.push_back(song);
    }
    const auto named = [](const std::vector<int>& v) { return (v.size() == 1 ? "song " : "songs ") + songRanges(v); };
    if (!others.empty()) return no(named(others) + " of " + shown + (others.size() == 1 ? " is" : " are") + " in the plan " + other + " already" + kNotApproved + hint);
    if (!gone.empty())
        return no(named(gone) + " of " + shown + (gone.size() == 1 ? " isn't" : " aren't") + " surely unsent any more" + kNotApproved + ". Make a new plan in a new run folder");
    // Built from what was read above, never from a second look: a note that doesn't read now must not be replaced by a new one.
    JsonArray plans = note.note["plans"].asArray();
    if (mine) {  // it may have been moved, or its plan has another cap
        Json& own = plans[static_cast<std::size_t>(entry - note.plans.begin())];
        own["run"] = Json(here);
        own["plan_sha256"] = Json(sha);
    } else
        plans.push_back(Json(JsonObject{{"run", Json(here)}, {"run_id", Json(runId)}, {"plan_sha256", Json(sha)}, {"songs", from["songs"]},
                                        {"at", Json(now)}, {"at_utc", Json(iso(now))}}));
    Json all = note.note.isObject() ? note.note : Json(JsonObject{{"schema", Json(kTakenOverSchema)}});
    all["plans"] = Json(std::move(plans));
    // A refusal after the first write: the old folder may be closed already.
    const std::string kClosed = ". Until you approve this plan, it may be that neither folder sends these songs. Approve it again";
    const auto unwritten = [&](const fs::path& what, const Error& e) {
        return no(pathToUtf8(fs::path(what).make_preferred()) + " could not be written (" + e.message + "), so the plan is not approved; nothing was sent" + kClosed);
    };
    // From the first of these steps on neither folder sends these songs until this plan is approved.
    if (!claim.ours()) return no(busy);
    if (!(all == note.note))  // written only when it changes
        if (const auto s = saveJson(file, all); !s.ok()) return unwritten(file, s.error());
    if (fs::exists(old / "consent.json", there) || there)
        if (const auto s = moveApprovalAside(old); !s.ok())
            return no("the approval of " + shown + " could not be withdrawn (" + s.error().message + "), so this plan is not approved; nothing was sent" + kClosed);
    if (!(loadJson(old / kTakenOverCopy) == std::optional<Json>(all)))
        if (const auto s = saveJson(old / kTakenOverCopy, all); !s.ok()) return unwritten(old / kTakenOverCopy, s.error());
    return claim.ours() ? okStatus() : no(busy + kClosed);
}

std::string replyReceiptMismatch(const fs::path& runDir, int cell, int attempt, const Json& record) {
    const fs::path dir = attemptDir(runDir, cell, attempt);
    auto receipt = loadJson(dir / kReplyReceiptFile);
    if (!receipt || !receipt->isObject() || (*receipt)["schema"].asString() != kReplyReceiptSchema) return "receipt_unreadable";
    const Json& rc = *receipt;
    // The run: absent equals absent; a folder with a run id file must match it too.
    if (rc.contains("run_id") != record.contains("run_id") || rc["run_id"].asString() != record["run_id"].asString()) return "run_id";
    if (auto id = loadJson(runDir / kRunIdFile); id && rc["run_id"].asString() != (*id)["run_id"].asString()) return "run_id";
    if (!rc["cell"].isInt() || rc["cell"].asInt() != cell) return "cell";
    if (!rc["attempt"].isInt() || rc["attempt"].asInt() != attempt) return "attempt";
    if (!rc["request_sha256"].isString() || rc["request_sha256"].asString() != record["request_sha256"].asString()) return "request_hash";
    const auto sumOf = [&dir](const char* file) -> std::string {
        std::error_code none;
        if (!fs::exists(dir / file, none)) return std::string();
        auto bytes = platform::readLimited(dir / file, std::size_t{64} << 20);
        return bytes.ok() ? sha256Hex(bytes.value()) : std::string();
    };
    const std::string reply = sumOf("reply.txt");
    if (reply.empty() || reply != rc["reply_sha256"].asString()) return "reply_hash";
    if (rc.contains("joined_sha256")) {
        const std::string joined = sumOf("joined.txt");
        if (joined.empty() || joined != rc["joined_sha256"].asString()) return "joined_hash";
    }
    if (rc["route_actual"].asString() != record["route_actual"].asString() || rc["mock"].asBool(false) != record["mock"].asBool(false))
        return "route";
    return std::string();
}

fs::path storedReply(const fs::path& runDir, int cell) {
    const int k = lastStartedAttempt(runDir, cell);
    if (k == 0) return {};
    const fs::path dir = attemptDir(runDir, cell, k);
    const auto r = loadJson(dir / "record.json");
    if (!r || (*r)["state"].asString() != "sending") return {};
    if (const auto v = loadJson(dir / "recovery.json"); v || fs::exists(dir / "recovery.json")) {
        if (!v || (*v)["code"].asString() != "factory.recovered_from_disk") return {};
        const auto bytes = platform::readLimited(dir / "reply.txt", std::size_t{64} << 20);
        if (!bytes.ok() || sha256Hex(bytes.value()) != (*v)["reply_sha256"].asString()) return {};
    } else if (!replyReceiptMismatch(runDir, cell, k, *r).empty()) {
        return {};
    }
    return dir / "reply.txt";
}

std::string storedAnswerHint(const fs::path& attemptDir) {
    std::error_code ec;
    const fs::path dir = fs::absolute(attemptDir, ec);
    if (ec || fs::exists(dir / "recovery.json", ec)) return {};  // a kept answer is read as it is
    const auto r = loadJson(dir / "record.json");
    if (!r) return {};
    const int cell = static_cast<int>((*r)["cell"].asInt());
    const fs::path stored = cell > 0 ? storedReply(dir.parent_path().parent_path().parent_path(), cell) : fs::path();
    if (stored.empty() || stored.parent_path().filename() != dir.filename()) return {};  // without one, that rerun sends and pays
    return ". `factory rerun --cell " + std::to_string(cell) + "` first looks for a stored answer and sends nothing if there is one";
}

std::vector<int> recoverSending(const fs::path& runDir, std::int64_t now) {
    std::vector<int> marked;
    auto cells = cellStates(runDir);
    if (!cells.ok()) return marked;
    auto lockNow = loadJson(runDir / "runner.lock");
    for (const auto& c : cells.value()) {
        if (c.attempt == 0) continue;
        const fs::path dir = attemptDir(runDir, c.number, c.attempt);
        auto r = loadJson(dir / "record.json");
        if (!r || (*r)["state"].asString() != "sending" || fs::exists(dir / "recovery.json")) continue;
        // MG-3675 FR-005: record.json stays as written; the recovery is a new file and an event.
        Json rec(JsonObject{{"schema", Json(kRecoverySchema)}, {"state", Json("uncertain")}, {"class", Json("uncertain")},
                            {"code", Json("factory.runner_gone")}, {"recovered_at", Json(now)}, {"recovered_at_utc", Json(iso(now))},
                            {"runner_pid", Json(static_cast<std::int64_t>(platform::currentProcessId()))},
                            {"epoch", Json(lockNow ? (*lockNow)["epoch"].asInt(0) : 0)}});
        // MG-4885: name each kept reply file before the rerun, and say that a rerun is a new paid send (outcome as MG-1373 FR-007).
        const std::vector<std::string> kept = keptReplyFiles(dir);
        // MG-1373 FR-005: the record's budget was never settled, so the spend stays counted at the worst case.
        rec["spend"] = Json("unknown_at_bound");
        // MG-1373: a reply saved before the runner ended is kept when its receipt checks out; it is never resent.
        std::string event = "uncertain";
        if (fs::exists(dir / kReplyReceiptFile)) {
            const std::string refused = replyReceiptMismatch(runDir, c.number, c.attempt, *r);
            if (refused.empty()) {
                auto receipt = loadJson(dir / kReplyReceiptFile);
                rec["state"] = Json((*receipt)["state"].asString() == "held" ? "held" : "replied");
                rec["class"] = Json("ok");
                rec["code"] = Json("factory.recovered_from_disk");
                rec["reply_sha256"] = (*receipt)["reply_sha256"];
                rec["next_action"] = Json("the reply was saved before the runner ended; it was checked and kept (not resent)");
                event = "recovered";
            } else {
                rec["receipt_refused"] = Json(refused);
            }
        }
        // MG-5006: the stored output shows a wrong or unproven login, another model or an unknown failure. The song failed as it would have
        // live, its text is kept, and the run that is starting stops for it before its first send.
        if (event == "uncertain")
            if (const auto fault = storedStreamFault(runDir, c.number, c.attempt)) {
                JsonArray files;
                for (std::size_t i = 0; i < fault->files.size(); ++i) {
                    std::error_code none;
                    if (!fs::exists(dir / fault->files[i], none)) (void)platform::saveAtomic(dir / fault->files[i], fault->texts[i]);
                    files.push_back(Json(fault->files[i]));
                }
                rec["state"] = Json("failed");
                rec["class"] = Json("other");
                rec["code"] = Json(fault->code);
                rec["failure"] = Json(JsonObject{{"code", Json(fault->code)}, {"message", Json(fault->found)}});
                rec["auth_source"] = Json(fault->keyToo ? "api_key_source" : "");  // that there was one, never its name
                if (fault->unreadable) rec["output_unreadable"] = Json(true);
                if (!files.empty()) rec["stopped_text"] = Json(JsonObject{{"files", Json(std::move(files))}});
                rec["next_action"] = Json(fault->nextAction);
                event = "recovered";
            }
        if (event != "recovered") {  // MG-4885: the kept files of a reply that was not adopted (absent on an adopted note)
            rec["next_action"] = Json(uncertainNextAction(c.number, kept, rec.contains("receipt_refused")));  // FR-007
            JsonArray keptNames;
            for (const auto& k : kept) keptNames.push_back(Json(k));
            rec["kept_files"] = Json(std::move(keptNames));
        }
        if (saveJson(dir / "recovery.json", rec).ok()) {
            marked.push_back(c.number);
            appendEvent(runDir, now, event, c.number, c.attempt, rec["state"].asString(), rec["code"].asString());
        }
    }
    return marked;
}

Json resetWaiting(const fs::path& runDir, std::int64_t now, const Liveness& live) {
    auto st = loadJson(runDir / "status.json");
    if (!st || (*st)["state"].asString() != "paused" || !st->contains("waiting")) return Json();
    if (!runnerAlive(runDir, now, live).value_or(false)) return Json();
    return (*st)["waiting"];
}

// MG-4916: a run, a watch and a plan are separate programs that write events.log. Another one that holds it delays an entry by
// at most this long and never stops a batch: the entry is then added without the turn, whole. Only a "start" entry that can't be
// written at all stops the batch, before the send (MG-4707, factory_run.cpp).
static constexpr std::chrono::seconds kEventWait{2};

static std::string eventLine(std::int64_t now, const std::string& kind, int cell, int attempt, const std::string& state, const std::string& code) {
    return iso(now) + '\t' + kind + '\t' + std::to_string(cell) + '\t' + std::to_string(attempt) + '\t' + clean(state) + '\t' + clean(code);
}

// Ruling 349: the entry that a new log begins with, so that it never hides that the earlier one is lost.
static std::string logLostLine(std::int64_t now) { return eventLine(now, "log_lost", 0, 1, "unknown", "an earlier events.log is lost"); }

bool appendEvent(const fs::path& runDir, std::int64_t now, const std::string& kind, int cell, int attempt,
                 const std::string& state, const std::string& code) {
    std::string line = eventLine(now, kind, cell, attempt, state, code);
    if (kind != "runner_start" && kind != "log_lost" && startedLogGone(runDir)) line = logLostLine(now) + "\n" + line;  // a run's first line comes just after runner.epoch
    RecordAppendOptions turn;
    turn.lockWait = kEventWait;
    turn.addWithoutLock = true;
    bool written = false;  // false: the entry is not there (MG-4200)
    (void)platform::tryWhileHeld({runDir / "events.log"}, [&] {  // MG-5245
        const auto added = appendRecordLine(runDir / "events.log", line, turn);
        written = added.ok();
        return written || (added.error().code != "io.open" && added.error().code != "io.read");
    });
    return written;
}

Status writeStatusTsv(const fs::path& runDir, bool runnerLive) {
    auto cells = cellStates(runDir, runnerLive);
    if (!cells.ok()) return Status::fail(cells.error().code, cells.error().message);
    std::string t = "cell\ttitle\tstate\tclass\tattempts\tlast_change_utc\tnext_action\n";
    for (const auto& c : cells.value()) {
        std::int64_t changed = 0;
        if (c.attempt > 0)
            if (auto r = loadJson(attemptDir(runDir, c.number, c.attempt) / "record.json"))
                changed = std::max({(*r)["started_at"].asInt(0), (*r)["ended_at"].asInt(0), (*r)["recovered_at"].asInt(0)});
        if (c.attempt > 0)
            if (auto v = loadJson(attemptDir(runDir, c.number, c.attempt) / "recovery.json"))
                changed = std::max(changed, (*v)["recovered_at"].asInt(0));
        t += std::to_string(c.number) + '\t' + clean(c.title) + '\t' + (c.attempt == 0 ? "waiting" : c.state) + '\t' +
             clean(c.cls) + '\t' + std::to_string(c.attempt) + '\t' + (changed ? iso(changed) : "") + '\t' +
             clean(c.nextAction) + '\n';
    }
    std::lock_guard<std::mutex> lock(fileMutex());
    const platform::HeldFileWait brief(std::chrono::milliseconds(250));  // MG-5245: a person may have the table open for hours; it is written often
    return platform::saveAtomic(runDir / "status.tsv", t);
}

Result<Completion> completion(const fs::path& runDir) {
    auto cells = cellStates(runDir);
    if (!cells.ok()) return Result<Completion>(cells.error());
    Completion c;
    c.cells = static_cast<int>(cells.value().size());
    for (const auto& s : cells.value())
        if (s.state == "replied") {
            ++c.delivered;
            if (s.joinNotAccepted) ++c.joinedNotAccepted;
        }
    c.percent = c.cells == 0 ? 0.0 : 100.0 * c.delivered / c.cells;
    const Json st = loadJson(runDir / "status.json").value_or(Json::object());
    c.attended = st["attended"].isNull() ? true : st["attended"].asBool(true);
    c.target = c.attended ? kTargetAttendedPercent : kTargetUnattendedPercent;
    c.met = c.cells > 0 && c.delivered * 100 >= c.target * c.cells;
    return c;
}

std::string completionLine(const Completion& c) {
    std::ostringstream o;
    o << "completion: delivered " << c.delivered << " of " << c.cells << " (" << static_cast<int>(c.percent) << "%); target "
      << c.target << "% " << (c.attended ? "attended" : "unattended") << ": " << (c.met ? "met" : "below");
    if (c.joinedNotAccepted > 0)  // MG-4250 FR-014: no person has accepted these joins yet
        o << "; " << c.joinedNotAccepted << " of them " << (c.joinedNotAccepted == 1 ? "was" : "were")
          << " joined from several replies and not yet accepted by a person";
    return o.str();
}

Result<WatchResult> watchOnce(const fs::path& runDir, std::int64_t now, std::int64_t stallSeconds, std::size_t offset,
                              bool stallPrinted, const Liveness& live) {
    using R = Result<WatchResult>;
    // MG-3772: a cell a live runner is sending reads `sending` (in flight), not uncertain; the stall rule is unchanged.
    auto cells = cellStates(runDir, runnerAlive(runDir, now, live).value_or(false));
    if (!cells.ok()) return R(cells.error());
    WatchResult w;
    std::map<std::string, int> counts;
    int waiting = 0, person = 0;
    for (const auto& c : cells.value()) {
        ++counts[c.attempt == 0 ? "waiting" : c.state];
        if (c.attempt == 0) ++waiting;
        if (needsPerson(c.state)) ++person;
    }
    std::ostringstream o;
    o << "counts:";
    bool first = true;
    for (const auto& [k, v] : counts) {
        o << (first ? " " : ", ") << k << " " << v;
        first = false;
    }
    o << "\n";
    if (auto c = completion(runDir); c.ok()) o << completionLine(c.value()) << "\n";
    if (auto log = platform::readLimited(runDir / "events.log", std::size_t{64} << 20); log.ok() && log.value().size() > offset) {
        o << log.value().substr(offset);
        w.offset = log.value().size();
    } else {
        w.offset = offset;
    }
    const std::string state = loadJson(runDir / "status.json").value_or(Json::object())["state"].asString("planned");
    if (const Json wait = resetWaiting(runDir, now, live); !wait.isNull()) {  // MG-3910: paused, but the runner goes on
        o << "waiting for the usage reset since " << wait["since_utc"].asString() << "; next usage reading "
          << wait["next_poll_at_utc"].asString() << ", at the latest until " << wait["until_utc"].asString() << "\n";
    } else if (state == "done") {
        w.ended = true;
        w.exitCode = 0;
    } else if (state == "stopped") {
        w.ended = true;
        w.exitCode = 5;
    } else if (state == "paused" || state == "waiting_for_release") {
        w.ended = true;
        w.exitCode = 4;
    } else if (state == "incomplete" || (waiting == 0 && person > 0 && state != "running")) {
        w.ended = true;
        w.exitCode = 3;
    } else if (state == "running") {
        int inFlight = 0;
        for (const auto& c : cells.value())
            if (c.attempt > 0 && ((c.state == "uncertain" && c.code.empty()) || c.state == "sending")) ++inFlight;
        const std::int64_t last = lastProgress(runDir, cells.value());
        if ((waiting > 0 || inFlight > 0) && now - last >= stallSeconds) {
            w.stalled = true;
            w.ended = true;
            w.exitCode = 6;
            const std::int64_t minutes = (now - last) / 60;
            RecordAppendOptions turn;
            turn.lockWait = kEventWait;
            // One entry per stall, also with several watches (MG-4916): the log itself tells, under its lock. stall.json decides nothing.
            const auto noted = appendRecordLine(runDir / "events.log", [&]() -> Result<std::string> {
                const auto lines = readRecordLines(runDir / "events.log");
                if (!lines.ok()) return lines.error();
                const std::string since = iso(last), kind = "\tstall\t", code = "\tfactory.stall";
                for (const auto& l : lines.value())
                    if (l.text.size() > since.size() + kind.size() + code.size() && l.text.compare(0, since.size(), since) >= 0 &&
                        l.text.compare(since.size(), kind.size(), kind) == 0 && l.text.compare(l.text.size() - code.size(), code.size(), code) == 0)
                        return std::string();
                const std::string line = eventLine(now, "stall", 0, 0, "running", "factory.stall");
                return startedLogGone(runDir) ? logLostLine(now) + "\n" + line : line;
            }, turn);
            const auto old = loadJson(runDir / "stall.json");
            if (noted.ok() && (!old || (*old)["last_progress"].asInt(-1) != last))
                (void)saveJson(runDir / "stall.json",
                               Json(JsonObject{{"minutes", Json(minutes)}, {"seconds", Json(now - last)},
                                               {"last_progress", Json(last)}, {"last_progress_utc", Json(iso(last))},
                                               {"cells_waiting", Json(waiting + inFlight)}, {"noticed_at_utc", Json(iso(now))}}));
            if (!stallPrinted)
                o << "STALL " << minutes << " minutes without an attempt starting or ending (" << waiting + inFlight
                  << " cells waiting; last progress " << iso(last) << "); nothing was changed: see `factory status --attention`\n";
        }
    }
    w.text = o.str();
    return w;
}

Result<Json> attention(const fs::path& runDir, std::int64_t now, std::int64_t stallSeconds, const Liveness& live) {
    auto cells = cellStates(runDir, runnerAlive(runDir, now, live).value_or(false));  // MG-3772
    if (!cells.ok()) return Result<Json>(cells.error());
    auto pin = loadJson(runDir / "run.json");
    const std::string dir = "--run " + runDir.generic_string();
    JsonArray items;
    auto add = [&](const std::string& kind, int cell, const std::string& what, const std::string& next) {
        items.push_back(Json(JsonObject{{"kind", Json(kind)}, {"cell", Json(cell)}, {"what", Json(what)}, {"next", Json(next)}}));
    };
    int waiting = 0;
    for (const auto& c : cells.value()) {
        if (c.attempt == 0) ++waiting;
        if (needsPerson(c.state))
            add("cell", c.number,
                "cell " + std::to_string(c.number) + " is " + c.state + (c.code.empty() ? "" : " (" + c.code + ")") +
                    (c.usageLimit && !c.usageLimit->recordedAs.empty() ? "; " + usageLimitNote(*c.usageLimit, c.number) : std::string()),  // MG-4745
                c.nextAction.empty() ? "factory rerun " + dir + " --cell " + std::to_string(c.number) : c.nextAction);
    }
    const std::string route = (*pin)["arm"]["route"].asString();
    if (route != "mock" && waiting > 0) {
        auto consent = loadJson(approvalFile(runDir));
        const std::string planSha = planSha256(*pin);
        const Json last = loadJson(runDir / "status.json").value_or(Json::object());
        const std::string lastCode = last["code"].asString();
        if (!consent || (*consent)["plan_sha256"].asString() != planSha)
            add("consent", 0, "the plan has no consent", "read the plan, then factory consent " + dir + " --plan-sha256 " + planSha);
        else if (lastCode == "consent.stale")  // MG-3675: the age limit, the CLI version or the program changed
            add("consent", 0, "the consent no longer covers this run: " + last["message"].asString(),
                "read the plan, then factory consent " + dir + " --plan-sha256 " + planSha);
        if (lastCode == "factory.usage_unsettled")  // MG-3675 FR-004: a budget receipt has no after-send reading
            add("usage", 0, "a send's budget receipt is unsettled: " + last["message"].asString(),
                "check the account's usage, then factory usage " + dir + " --five-hour P --weekly P");
        auto u = loadJson(runDir / "usage.json");
        std::int64_t lastSend = 0;
        for (const auto& c : cells.value())
            for (int k = 1; k <= c.attempt; ++k)
                if (auto r = loadJson(attemptDir(runDir, c.number, k) / "record.json")) lastSend = std::max(lastSend, (*r)["started_at"].asInt(0));
        const std::int64_t readAt = u ? (*u)["read_at"].asInt(0) : 0;
        const std::int64_t seen = u ? (*u)["sends_seen"].asInt(-1) : -1;
        const bool after = seen >= 0 ? seen == startedSends(runDir) : readAt > lastSend;  // FR-010: by send count when known
        if ((!u || now - readAt > 600 || !after) && resetWaiting(runDir, now, live).isNull())  // MG-3910: the wait reads itself
            add("usage", 0, "no fresh usage reading (each CLI send needs one)", "factory usage " + dir + " --five-hour P --weekly P");
    }
    const int pilot = static_cast<int>((*pin)["pilot"].asInt(0));
    for (const LostRecord& l : undecidedRecords(runDir, planSha256(*pin)))  // MG-4833
        add("record", l.cell, l.sentence, "put back a copy of the file, or read the plan and factory consent " + dir + " --plan-sha256 " + planSha256(*pin));
    const auto released = pilot > 0 ? releasedBy(runDir) : Result<std::string>(std::string());
    if (!released.ok()) add("release", 0, released.error().message, "read the pilot, then factory release " + dir + " --author NAME");
    if (pilot > 0 && released.ok() && released.value().empty()) {
        bool pilotDone = true;
        for (std::size_t i = 0; i < cells.value().size() && static_cast<int>(i) < pilot; ++i)
            if (cells.value()[i].attempt == 0) pilotDone = false;
        if (pilotDone && waiting > 0)
            add("release", 0, "the pilot of " + std::to_string(pilot) + " cells has run", "read it, then factory release " + dir + " --author NAME");
    }
    if (fs::exists(runDir / "PAUSE")) add("pause", 0, "the PAUSE file is set", "factory resume " + dir);
    if (fs::exists(runDir / "STOP")) add("stop", 0, "the STOP file is set", "factory resume " + dir + " (clears STOP)");
    if (auto alive = runnerAlive(runDir, now, live); alive && !*alive)
        add("runner", 0, "the runner holding runner.lock is gone", "factory run (the same command) to take the lock over and resume");
    const std::string state = loadJson(runDir / "status.json").value_or(Json::object())["state"].asString();
    if (state == "done" || state == "stopped" || state == "incomplete")  // owner decision 207
        if (auto c = completion(runDir); c.ok() && !c.value().met)
            add("completion", 0, "the batch is below its target: " + completionLine(c.value()),
                "read the cells above; rerun or report the batch as not working");
    if (state == "running") {
        const std::int64_t last = lastProgress(runDir, cells.value());
        int inFlight = 0;
        for (const auto& c : cells.value())
            if (c.attempt > 0 && ((c.state == "uncertain" && c.code.empty()) || c.state == "sending")) ++inFlight;
        if (waiting + inFlight > 0 && now - last >= stallSeconds)
            add("stall", 0, "no attempt started or ended for " + std::to_string((now - last) / 60) + " minutes",
                "read events.log; end the hung call or factory stop " + dir);
    }
    return Json(JsonObject{{"items", Json(items)}});
}

}  // namespace mg::ai::factory
