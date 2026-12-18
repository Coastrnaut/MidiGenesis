// MG-3656: the factory run folder and the batch runner (see midigenesis/ai/factory.h and
// specs/3656-mg-3656-factory-batch). One run is one factory arm label and one pool. Each send is gated, in this order,
// by the STOP file, the PAUSE file, the cap and (routes on the subscription) consent and a fresh usage reading; its
// record is written before the send and rewritten before the line is printed; a failure is recorded, never retried.
#include <algorithm>
#include <ctime>
#include <map>
#include <set>
#include <mutex>
#include <thread>
#include <chrono>
#include <condition_variable>

#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::int64_t systemNow() { return static_cast<std::int64_t>(std::time(nullptr)); }

Status saveJson(const fs::path& p, const Json& j) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    return platform::saveAtomic(p, j.dump(1) + "\n");
}
Status saveText(const fs::path& p, const std::string& s) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    return platform::saveAtomic(p, s);
}
std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

std::string cellFolderName(int n) {
    std::string s = std::to_string(n);
    return std::string(s.size() < 3 ? 3 - s.size() : 0, '0') + s;
}
fs::path cellDir(const fs::path& run, int n) { return run / "cells" / cellFolderName(n); }
fs::path attemptDir(const fs::path& run, int n, int k) { return cellDir(run, n) / ("attempt-" + std::to_string(k)); }

int lastAttempt(const fs::path& run, int n) {
    int k = 0;
    while (fs::exists(attemptDir(run, n, k + 1))) ++k;
    return k;
}

StructuredRequest requestFor(const Arm& arm, const std::string& text, const std::string& system = std::string()) {
    StructuredRequest r;
    r.model = arm.model;
    r.system = system;  // MG-3654 amendment 006: a sheet's system text ("" for create-v1)
    r.turns.push_back(ChatTurn{"user", text, {}, {}, {}});
    r.maxTokens = arm.maxTokens;
    r.role = "factory";
    return r;
}

// Refusals that stop the run (FR-010): spend, credit, login or usage limits.
bool spendLike(const ProviderFailure& f) {
    if (f.kind == FailureKind::SpendLimit || f.kind == FailureKind::Authentication) return true;
    std::string t = f.message + " " + f.code;
    std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const char* w : {"usage limit", "credit balance", "spend limit", "spending limit", "usage_limit", "login"})
        if (t.find(w) != std::string::npos) return true;
    return false;
}

std::string iso(std::int64_t t) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(t));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

struct UsageCheck {
    std::string halt;  // "" | paused | stopped
    std::string code, message;
    UsageReading reading;  // the reading the send went on (when halt is "")
};

std::optional<UsageReading> typedInReading(const fs::path& run) {
    auto j = loadJson(run / "usage.json");
    if (!j) return std::nullopt;
    UsageReading r;
    r.fiveHourPercent = (*j)["five_hour_percent"].asDouble(-1);
    r.weeklyPercent = (*j)["weekly_percent"].asDouble(-1);
    r.readAt = (*j)["read_at"].asInt(0);
    r.source = (*j)["source"].asString();
    return r;
}

UsageCheck checkUsage(const std::optional<UsageReading>& j, const Arm& arm, std::int64_t now, std::optional<std::int64_t> lastSend) {
    UsageReading r = j.value_or(UsageReading{});
    if (!j || !validateUsageReading(r).ok())
        return {"paused", "factory.usage_unknown",
                "no valid usage reading: enter one with `factory usage --run DIR --five-hour P --weekly P`; nothing was sent"};
    if (!readingFresh(r, now, lastSend))
        return {"paused", "factory.usage_stale",
                "the usage reading is older than 10 minutes or than the last send; enter a new one (a reading is valid for 10 "
                "minutes and not after a send); nothing was sent"};
    if (r.weeklyPercent >= kCliWeeklyStopPercent)
        return {"stopped", "cli.usage.weekly_stop", "weekly usage is at or above the 79% stop; the run stops"};
    if (r.fiveHourPercent >= arm.pauseLimit)
        return {"paused", "cli.usage.five_hour_pause", "five-hour usage is at or above the pause limit; nothing was sent"};
    UsageCheck ok;
    ok.reading = r;
    return ok;
}

std::optional<std::int64_t> lastSendStart(const fs::path& run) {
    std::optional<std::int64_t> last;
    std::error_code ec;
    if (!fs::exists(run / "cells")) return last;
    for (const auto& c : fs::directory_iterator(run / "cells", ec))
        for (const auto& a : fs::directory_iterator(c.path(), ec))
            if (auto r = loadJson(a.path() / "record.json"); r && (*r)["started_at"].isInt())
                last = std::max(last.value_or(0), (*r)["started_at"].asInt());
    return last;
}

}  // namespace

Outcome classify(const StructuredResponse& r, int cell) {
    const std::string rerun = "factory rerun --cell " + std::to_string(cell);
    if (r.ok && r.stopReason == StopReason::Refusal)
        return {"refused_by_model", "held", "", "reword the brief (a recorded brief edit), then " + rerun};
    if (r.ok && !r.text.empty()) return {"ok", "replied", "", ""};
    if (r.ok) return {"malformed", "failed", "", rerun};
    const ProviderFailure& f = r.failure;
    if (f.kind == FailureKind::Refusal) return {"refused_by_model", "held", "", "reword the brief (a recorded brief edit), then " + rerun};
    if (spendLike(f)) return {"spend", "refused", "stop", "wait for the limit to reset or raise it, then run again"};
    if (f.kind == FailureKind::RateLimited || f.kind == FailureKind::Overloaded) return {"rate_limit", "refused", "pause", "run again later"};
    if (f.kind == FailureKind::MalformedResponse) return {"malformed", "failed", "", rerun};
    if (f.kind == FailureKind::Timeout) return {"timeout", "uncertain", "", "the call passed its wall limit and was ended with all it started; " + rerun};
    return {"other", "failed", "", "read the record, then " + rerun};
}

Result<Json> planRun(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256, const fs::path& runDir,
                     int pilot, const std::string& purpose, const std::string& poolSchema, const std::string& protocolSha256,
                     const std::string& pinLockSha256, const Json& interleave) {
    static const std::set<std::string> kPurposes{"study", "pilot", "smoke", "dev", "conformance"};
    if (!kPurposes.count(purpose))
        return Result<Json>::fail("factory.purpose", "--purpose is study, pilot, smoke, dev or conformance");
    if (pilot < 0 || pilot > static_cast<int>(cells.size()))
        return Result<Json>::fail("factory.pilot", "--pilot is 1..the number of cells");
    JsonArray rows;
    std::vector<std::string> texts;
    for (const auto& c : cells) {
        auto t = cellRequestText(c);
        if (!t.ok()) return Result<Json>(t.error());
        texts.push_back(t.value());
        Json row(JsonObject{{"number", Json(c.number)}, {"title", Json(c.title)}, {"seed", Json(c.seed)},
                            {"brief_sha256", Json(sha256Hex(c.brief))}, {"request_sha256", Json(sha256Hex(t.value()))}});
        if (!c.system.empty()) row["system_sha256"] = Json(sha256Hex(c.system));  // MG-3654 amendment 006
        if (!c.anchor.isNull()) row["anchor"] = c.anchor;  // MG-3686: part of the plan the person approves
        rows.push_back(std::move(row));
    }
    Json pin(JsonObject{{"schema", Json(kRunSchema)}, {"label", Json(arm.label)}, {"arm", arm.json},
                        {"pool_sha256", Json(poolSha256)}, {"pool_schema", Json(poolSchema)}, {"cells", Json(rows)}, {"pilot", Json(pilot)},
                        {"purpose", Json(purpose)}});
    if (!interleave.isNull()) pin["interleave"] = interleave;  // MG-3690: part of the plan consent approves
    // MG-3679: a study names its protocol and pin-lock record, both pinned; nothing is written without them.
    const auto hex64 = [](const std::string& h) {
        return h.size() == 64 && std::all_of(h.begin(), h.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
    };
    if (purpose == "study") {
        if (!hex64(protocolSha256) || !hex64(pinLockSha256))
            if (!loadJson(runDir / "run.json"))
                return Result<Json>::fail("study.unpinned", "a study needs --protocol-sha256 and --pin-lock-sha256 (64 lower-case hex "
                                                            "characters each); nothing was planned or sent");
        if (hex64(protocolSha256) && hex64(pinLockSha256))
            pin["study"] = Json(JsonObject{{"protocol_sha256", Json(protocolSha256)}, {"pin_lock_sha256", Json(pinLockSha256)}});
    } else if (!protocolSha256.empty() || !pinLockSha256.empty()) {
        return Result<Json>::fail("study.purpose", "--protocol-sha256 and --pin-lock-sha256 belong to --purpose study only");
    }
    for (const auto& part : fs::absolute(runDir)) {  // owner decision 208: the app writes nothing into MidiGenesis-out
        std::string name = part.generic_string();
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (name == "midigenesis-out")
            return Result<Json>::fail("factory.out_repo", "run folders never live in MidiGenesis-out; use a folder outside it");
    }
    const fs::path p = runDir / "run.json";
    if (auto old = loadJson(p)) {
        Json again = pin;
        again["pilot"] = (*old)["pilot"];  // a later run keeps the planned pilot and purpose
        again["purpose"] = (*old)["purpose"];
        // A later run without the hashes keeps the planned study pin; other hashes are another run (factory.mixed).
        if (old->contains("study") && protocolSha256.empty() && pinLockSha256.empty()) again["study"] = (*old)["study"];
        // MG-3690: a later plain run (factory run, rerun) keeps the planned interleave pin; another pin is another run.
        if (old->contains("interleave") && interleave.isNull()) again["interleave"] = (*old)["interleave"];
        if ((*old)["purpose"].asString() == "study" && !old->contains("study"))
            return Result<Json>::fail("study.unpinned", "this study run was planned without a protocol and pin-lock record; it is not a study");
        if (!(*old == again))
            return Result<Json>::fail("factory.mixed", "this run folder belongs to another factory arm label or pool; runs never pool");
        return *old;
    }
    std::error_code ec;
    if (fs::exists(runDir) && !fs::is_empty(runDir, ec))
        return Result<Json>::fail("factory.mixed", "use a new folder or the run's own folder");
    for (std::size_t i = 0; i < cells.size(); ++i)  // FR-018: the frozen outbound bytes of every cell
    {
        if (auto s = saveText(cellDir(runDir, cells[i].number) / "request.txt", texts[i]); !s.ok()) return Result<Json>(s.error());
        if (!cells[i].system.empty())
            if (auto s = saveText(cellDir(runDir, cells[i].number) / "system.txt", cells[i].system); !s.ok()) return Result<Json>(s.error());
    }
    if (auto s = saveJson(p, pin); !s.ok()) return Result<Json>(s.error());
    if (auto s = saveJson(runDir / "status.json", Json(JsonObject{{"state", Json("planned")}})); !s.ok()) return Result<Json>(s.error());
    return pin;
}

Status writeUsage(const fs::path& runDir, double fiveHour, double weekly, std::int64_t now) {
    UsageReading r{fiveHour, weekly, now, "entered"};
    if (auto v = validateUsageReading(r); !v.ok()) return v;
    if (!fs::exists(runDir / "run.json")) return Status::fail("factory.run", "not a factory run folder");
    return saveJson(runDir / "usage.json",
                    Json(JsonObject{{"five_hour_percent", Json(fiveHour)}, {"weekly_percent", Json(weekly)},
                                    {"read_at", Json(now)}, {"read_at_utc", Json(iso(now))}, {"source", Json("entered")}}));
}

std::string planSha256(const Json& pin) { return sha256Hex(pin.dump()); }

Status writeConsent(const fs::path& runDir, const std::string& planSha, std::int64_t now) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    if (planSha256(*pin) != planSha)
        return Status::fail("consent.mismatch", "the sha256 is not this run's recorded plan; read the plan again");
    const Json& arm = (*pin)["arm"];
    return saveJson(runDir / "consent.json",
                    Json(JsonObject{{"label", (*pin)["label"]}, {"route", arm["route"]}, {"model", arm["model"]},
                                    {"cli_version", arm["cli_version"]}, {"plan_sha256", Json(planSha)},
                                    {"cells", Json(static_cast<std::int64_t>((*pin)["cells"].size()))},
                                    {"accepted_at", Json(now)}, {"accepted_at_utc", Json(iso(now))}}));
}

Status releaseRun(const fs::path& runDir, const std::string& author, std::int64_t now) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    if ((*pin)["pilot"].asInt(0) == 0) return Status::fail("factory.release", "this run has no pilot to release");
    if (author.empty() || author.size() > 120) return Status::fail("factory.release", "--author NAME (1..120 characters) is required");
    if (fs::exists(runDir / "release.json")) return Status::fail("factory.release", "the run is already released");
    return saveJson(runDir / "release.json", Json(JsonObject{{"author", Json(author)}, {"actor", Json("person:" + author)}, {"released_at", Json(now)},
                                                             {"released_at_utc", Json(iso(now))}}));
}

Status setFlag(const fs::path& runDir, const std::string& name, bool on) {
    if (!fs::exists(runDir / "run.json")) return Status::fail("factory.run", "not a factory run folder");
    std::error_code ec;
    if (!on) {
        fs::remove(runDir / name, ec);
        return okStatus();
    }
    return saveText(runDir / name, "set by factory " + std::string(name == "STOP" ? "stop" : "pause") + "\n");
}

Result<std::vector<CellState>> cellStates(const fs::path& runDir) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Result<std::vector<CellState>>::fail("factory.run", "not a factory run folder");
    std::vector<CellState> out;
    for (const auto& c : (*pin)["cells"].asArray()) {
        CellState s;
        s.number = static_cast<int>(c["number"].asInt());
        s.title = c["title"].asString();
        s.attempt = lastAttempt(runDir, s.number);
        s.state = "pending";
        if (s.attempt > 0) {
            auto r = loadJson(attemptDir(runDir, s.number, s.attempt) / "record.json");
            s.state = r ? (*r)["state"].asString() : "sending";
            s.code = r ? (*r)["code"].asString() : "";
            s.cls = r ? (*r)["class"].asString() : "";
            s.nextAction = r ? (*r)["next_action"].asString() : "";
            if (s.state == "sending") {
                s.cls = "uncertain";
                s.nextAction = "the send has no outcome (interrupted); check the account, then factory rerun --cell " + std::to_string(s.number);
            }
            if (s.state == "sending") s.state = "uncertain";
        }
        out.push_back(s);
    }
    return out;
}

Result<Json> runStatus(const fs::path& runDir) {
    auto states = cellStates(runDir);
    if (!states.ok()) return Result<Json>(states.error());
    Json st = loadJson(runDir / "status.json").value_or(Json::object());
    JsonArray cells;
    std::map<std::string, int> counts;
    for (const auto& s : states.value()) {
        ++counts[s.state];
        cells.push_back(Json(JsonObject{{"number", Json(s.number)}, {"title", Json(s.title)}, {"attempt", Json(s.attempt)},
                                        {"state", Json(s.state)}, {"code", Json(s.code)}, {"class", Json(s.cls)},
                                        {"next_action", Json(s.nextAction)}}));
    }
    JsonObject c;
    for (const auto& [k, v] : counts) c[k] = Json(v);
    st["cells"] = Json(cells);
    st["counts"] = Json(c);
    st["pause_file"] = Json(fs::exists(runDir / "PAUSE"));
    st["stop_file"] = Json(fs::exists(runDir / "STOP"));
    if (auto done = completion(runDir); done.ok())
        st["completion"] = Json(JsonObject{{"delivered", Json(done.value().delivered)}, {"cells", Json(done.value().cells)},
                                           {"percent", Json(done.value().percent)}, {"attended", Json(done.value().attended)},
                                           {"target_percent", Json(done.value().target)}, {"met", Json(done.value().met)}});
    return st;
}

Result<RunResult> runFactory(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256,
                             const RouteResolver& resolve, const RunOptions& opt) {
    using R = Result<RunResult>;
    if (opt.jobs < 1 || opt.jobs > kMaxJobs) return R::fail("factory.jobs", "jobs is 1..16");
    if (opt.capCells && *opt.capCells < 1) return R::fail("factory.cap", "--cap-cells is at least 1");
    const auto now = opt.clock ? opt.clock : std::function<std::int64_t()>(systemNow);
    const fs::path& run = opt.runDir;
    auto pin = planRun(arm, cells, poolSha256, run, opt.pilot, opt.purpose, opt.poolSchema, opt.protocolSha256, opt.pinLockSha256,
                       opt.interleave);
    if (!pin.ok()) return R(pin.error());
    // MG-3690: the order stamp of each cell of an interleaved run (first attempts and reruns alike).
    std::map<int, Json> orderStamp;
    if (pin.value().contains("interleave")) {
        const Json& il = pin.value()["interleave"];
        for (const auto& p : il["positions"].asArray())
            orderStamp[static_cast<int>(p["cell"].asInt())] =
                Json(JsonObject{{"seed", il["order_seed"]}, {"position", p["position"]}, {"order_sha256", il["order_sha256"]}});
    }
    std::map<int, std::string> texts;  // FR-018: the frozen bytes, checked against the pin
    std::map<int, std::string> systems;  // MG-3654 amendment 006: a sheet's frozen system text per cell
    for (const auto& row : pin.value()["cells"].asArray()) {
        const int n = static_cast<int>(row["number"].asInt());
        auto t = platform::readLimited(cellDir(run, n) / "request.txt", std::size_t{1} << 20);
        if (!t.ok() || sha256Hex(t.value()) != row["request_sha256"].asString())
            return R::fail("factory.request_changed", "cell " + std::to_string(n) + ": the planned request bytes are missing or changed; nothing was sent");
        texts[n] = t.value();
        if (row.contains("system_sha256")) {  // MG-3654 amendment 006: the sheet's system text, frozen like the request
            auto sys = platform::readLimited(cellDir(run, n) / "system.txt", std::size_t{1} << 20);
            if (!sys.ok() || sha256Hex(sys.value()) != row["system_sha256"].asString())
                return R::fail("factory.request_changed", "cell " + std::to_string(n) + ": the planned system text is missing or changed; nothing was sent");
            systems[n] = sys.value();
        }
    }
    const int pilot = static_cast<int>(pin.value()["pilot"].asInt(0));
    const bool held = pilot > 0 && !fs::exists(run / "release.json");
    RunResult res;
    res.cell1Text = texts.begin()->second;
    res.planSha256 = planSha256(pin.value());
    if (opt.dryRun) {  // FR-012: no route, no program, no connection
        res.state = "planned";
        return res;
    }
    auto route = resolve(arm, run);
    if (!route.ok()) return R(route.error());
    Route& rt = *route.value();
    // MG-3681 follow-up (route fallback): a real route other than the arm's never serves the arm's cells; nothing is sent.
    if (!rt.isMock() && rt.name() != arm.route)
        return R::fail("factory.route_mismatch", "the arm names route " + arm.route + " but the host resolved route " + rt.name() +
                                                     "; a fallback route is never used for the arm's cells; nothing was sent");
    if (rt.usesSubscriptionGuard()) {  // FR-014
        auto consent = loadJson(run / "consent.json");
        if (!consent || (*consent)["plan_sha256"].asString() != res.planSha256)  // owner decision 201: the plan once
            return R::fail("consent.required",
                           "read the plan (every cell's brief and request hash, the arm, N and the pilot) and approve it with "
                           "`factory consent --run DIR --plan-sha256 SHA`; nothing was sent");
    }
    // The work: one rerun cell, or every cell with no attempt yet (FR-003, FR-006, FR-007).
    // MG-3669: one runner per folder; a dead runner's unanswered send becomes uncertain (never resent).
    auto taken = takeRunnerLock(run, now(), opt.liveness);
    if (!taken.ok()) return R(taken.error());
    struct Unlock {
        const fs::path& run;
        ~Unlock() { releaseRunnerLock(run); }
    } unlock{run};
    appendEvent(run, now(), "runner_start");
    if (!taken.value().isNull())
        appendEvent(run, now(), "takeover", 0, 0, taken.value()["reason"].asString(),
                    "old pid " + std::to_string(taken.value()["old_pid"].asInt()));
    (void)recoverSending(run, now());
    (void)saveJson(run / "status.json", Json(JsonObject{{"state", Json("running")}, {"started_at", Json(now())}, {"attended", Json(opt.attended)}}));
    (void)writeStatusTsv(run);
    std::mutex beatMutex;
    std::condition_variable beatCv;
    bool beatStop = false;
    std::thread beat([&] {
        std::unique_lock<std::mutex> lk(beatMutex);
        while (!beatCv.wait_for(lk, std::chrono::seconds(std::max(1, opt.heartbeatSeconds)), [&] { return beatStop; })) {
            (void)heartbeatRunnerLock(run, now());
            (void)writeStatusTsv(run);
        }
    });
    struct StopBeat {
        std::mutex& m;
        std::condition_variable& cv;
        bool& stop;
        std::thread& t;
        ~StopBeat() {
            { std::lock_guard<std::mutex> g(m); stop = true; }
            cv.notify_all();
            if (t.joinable()) t.join();
        }
    } stopBeat{beatMutex, beatCv, beatStop, beat};

    std::vector<const Cell*> work;
    if (opt.rerunCell) {
        auto it = std::find_if(cells.begin(), cells.end(), [&](const Cell& c) { return c.number == *opt.rerunCell; });
        if (it == cells.end()) return R::fail("factory.rerun", "no cell " + std::to_string(*opt.rerunCell) + " in this run");
        if (lastAttempt(run, it->number) == 0) return R::fail("factory.rerun", "cell " + std::to_string(it->number) + " has no attempt yet; use run");
        work.push_back(&*it);
    } else {
        for (std::size_t i = 0; i < cells.size(); ++i)
            if (lastAttempt(run, cells[i].number) == 0 && !(held && static_cast<int>(i) >= pilot) &&
                (!opt.onlyCell || cells[i].number == *opt.onlyCell))
                work.push_back(&cells[i]);
    }

    std::mutex m;
    std::size_t next = 0;
    std::string halt, haltCode, haltMessage;
    std::optional<std::int64_t> lastSend = lastSendStart(run);
    const Json routeIdentity = rt.identity();
    const std::string purpose = pin.value()["purpose"].asString("dev");
    std::string version = thisBuild().engineVersion;  // "midigenesis <version>"
    if (const auto sp = version.rfind(' '); sp != std::string::npos) version = version.substr(sp + 1);
    const std::string actor = "tool:midigenesis-factory@" + version;  // §3: an actor on every record and transformation
    std::string consentReceipt = "none";  // §3: consent.receipt_id = sha256 of the consent.json bytes the run checked
    if (auto c = platform::readLimited(run / "consent.json", std::size_t{1} << 20); c.ok()) consentReceipt = "consent:" + sha256Hex(c.value());
    Json budget(JsonObject{{"receipt_id", Json("none")}, {"usage_source", Json("none")}});

    auto gate = [&]() -> bool {  // under m: may the next send start?
        if (!halt.empty() || next >= work.size()) return false;
        if (fs::exists(run / "STOP")) { halt = "stopped"; haltCode = "factory.stop_file"; haltMessage = "the STOP file is set"; return false; }
        if (fs::exists(run / "PAUSE")) { halt = "paused"; haltCode = "factory.pause_file"; haltMessage = "the PAUSE file is set"; return false; }
        if (opt.capCells && res.sends >= *opt.capCells) { halt = "paused"; haltCode = "factory.cap"; haltMessage = "the cell cap is reached"; return false; }
        if (rt.usesSubscriptionGuard()) {  // FR-009: re-read before every send
            auto u = checkUsage(opt.usage ? opt.usage() : typedInReading(run), arm, now(), lastSend);
            if (!u.halt.empty()) { halt = u.halt; haltCode = u.code; haltMessage = u.message; return false; }
            Json before(JsonObject{{"five_hour_percent", Json(u.reading.fiveHourPercent)}, {"weekly_percent", Json(u.reading.weeklyPercent)},
                                   {"read_at", Json(u.reading.readAt)}});
            budget = Json(JsonObject{{"receipt_id", Json("usage:" + sha256Hex(before.dump()))}, {"usage_before", before},
                                     {"usage_source", Json(opt.usage ? "reader" : "entered")}});
        }
        return true;
    };

    auto worker = [&]() {
        std::unique_ptr<RouteSender> sender;
        while (true) {
            const Cell* cell = nullptr;
            int attempt = 0;
            std::int64_t started = 0;
            Json rec;
            fs::path dir;
            {
                std::lock_guard<std::mutex> lock(m);
                if (!gate()) return;
                cell = work[next++];
                attempt = lastAttempt(run, cell->number) + 1;
                dir = attemptDir(run, cell->number, attempt);
                started = now();
                rec = Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"song_id", Json(arm.label + ":" + std::to_string(cell->number))},
                                      {"label", Json(arm.label)}, {"purpose", Json(purpose)},
                                      {"route_assigned", Json(arm.route)}, {"route_actual", Json(rt.name())},
                                      {"route_match", Json(arm.route == rt.name())}, {"mock", Json(rt.isMock())},
                                      {"consent_receipt_id", Json(consentReceipt)}, {"budget", budget}, {"actor", Json(actor)},
                                      {"cell", Json(cell->number)}, {"title", Json(cell->title)},
                                      {"seed", Json(cell->seed)}, {"attempt", Json(attempt)}, {"state", Json("sending")},
                                      {"request_sha256", Json(sha256Hex(texts[cell->number]))}, {"route_identity", routeIdentity},
                                      {"started_at", Json(started)}, {"started_at_utc", Json(iso(started))}});
                if (auto st = orderStamp.find(cell->number); st != orderStamp.end()) rec["order"] = st->second;  // MG-3690
                if (!cell->anchor.isNull()) rec["anchor"] = cell->anchor;  // MG-3686
                if (auto s = saveJson(dir / "record.json", rec); !s.ok()) {  // FR-005: no record, no send
                    halt = "stopped"; haltCode = s.error().code; haltMessage = "the record could not be written: " + s.error().message;
                    return;
                }
                lastSend = started;
                appendEvent(run, started, "start", cell->number, attempt, "sending");
                ++res.sends;
            }
            if (!sender) sender = rt.makeSender();
            SendOutcome out = sender->send(requestFor(arm, texts[cell->number], systems.count(cell->number) ? systems.at(cell->number) : std::string()), dir);
            const StructuredResponse& resp = out.response;
            if (!out.rawStream.empty()) (void)saveText(dir / "stream.jsonl", out.rawStream);
            const Outcome oc = classify(resp, cell->number);
            std::string state = oc.state, code;
            if (oc.cls != "ok") {
                code = resp.failure.code.empty() ? (oc.cls == "malformed" ? std::string("factory.empty_reply") : oc.cls) : resp.failure.code;
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json(resp.failure.message)}});
            } else {
                (void)saveText(dir / "reply.txt", resp.text);
                const std::string replySha = sha256Hex(resp.text);
                rec["reply_sha256"] = Json(replySha);
                std::vector<std::string> turns = out.turns.empty() && !out.rawStream.empty() ? assistantTurnTexts(out.rawStream) : out.turns;
                rec["turns"] = Json(static_cast<std::int64_t>(std::max<std::size_t>(turns.size(), 1)));
                Join j = turns.size() > 1 ? joinTurns(turns) : Join{};
                if (turns.size() > 1 && (j.joined || !j.resolved)) {  // FR-011: flagged; the raw reply stays as it came
                    if (!j.resolved) {
                        state = "held";
                        code = "factory.seam_unresolved";
                        rec["joined"] = Json(JsonObject{{"resolved", Json(false)}, {"note", Json(j.unresolvedNote)}});
                    } else {
                        (void)saveText(dir / "joined.txt", j.text);
                        JsonArray seams;
                        for (const auto& s : j.seams) seams.push_back(Json(JsonObject{{"kind", Json(s.kind)}, {"note", Json(s.note)}}));
                        rec["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", Json(sha256Hex(j.text))},
                                                        {"parent_sha256", Json(replySha)}, {"seams", Json(seams)},
                                                        {"actor", Json(actor)}});
                    }
                }
            }
            rec["class"] = Json(oc.cls);
            rec["next_action"] = Json(state == "held" && oc.cls == "ok"
                                          ? "read joined turns by hand or factory rerun --cell " + std::to_string(cell->number)
                                          : oc.nextAction);
            const std::int64_t ended = now();
            rec["state"] = Json(state);
            rec["code"] = Json(code);
            rec["provider"] = Json(resp.providerName);
            rec["model_served"] = Json(resp.model);
            rec["stop_reason"] = Json(stopReasonName(resp.stopReason));
            rec["usage"] = Json(JsonObject{{"reported", Json(resp.usage.reported)}, {"input_tokens", Json(resp.usage.inputTokens)},
                                           {"output_tokens", Json(resp.usage.outputTokens)}});
            if (!out.identity.isNull()) rec["send_identity"] = out.identity;
            rec["ended_at"] = Json(ended);
            rec["ended_at_utc"] = Json(iso(ended));
            const Status saved = saveJson(dir / "record.json", rec);  // before display (FR-005)
            std::lock_guard<std::mutex> lock(m);
            if (!saved.ok()) { halt = "stopped"; haltCode = saved.error().code; haltMessage = "the record could not be rewritten"; }
            appendEvent(run, ended, "end", cell->number, attempt, state, code);
            (void)writeStatusTsv(run);
            if (opt.print)
                opt.print(Json(JsonObject{{"cell", Json(cell->number)}, {"attempt", Json(attempt)}, {"state", Json(state)},
                                          {"code", Json(code)}}).dump());
            // A spend stop outranks a pause another worker set meanwhile (a used-up reading, a cap): the run stops.
            if (!oc.runEffect.empty() && (halt.empty() || (halt == "paused" && oc.runEffect != "pause"))) {
                if (oc.runEffect == "pause") {
                    halt = "paused"; haltCode = "factory.rate_limited";
                    haltMessage = "cell " + std::to_string(cell->number) + " was rate limited; the run pauses (no switch)";
                } else {
                    halt = "stopped"; haltCode = "factory.spend_refusal";
                    haltMessage = "cell " + std::to_string(cell->number) + ": " + code + ": the run stops";
                }
            }
        }
    };
    {
        const int n = std::min<int>(opt.jobs, static_cast<int>(std::max<std::size_t>(work.size(), 1)));
        std::vector<std::thread> threads;
        for (int i = 0; i < n; ++i) threads.emplace_back(worker);
        for (auto& t : threads) t.join();
    }

    auto states = cellStates(run);
    int open = 0;
    for (const auto& s : states.value())
        if (s.state == "pending" || s.state == "uncertain" || s.state == "failed") ++open;
    if (!halt.empty()) {
        res.state = halt;
        res.code = haltCode;
        res.message = haltMessage;
        res.exitCode = halt == "paused" ? 4 : 5;
    } else if (held && !opt.rerunCell && open > 0) {
        bool pilotOpen = false;
        for (std::size_t i = 0; i < states.value().size() && static_cast<int>(i) < pilot; ++i)
            if (states.value()[i].state == "pending") pilotOpen = true;
        if (!pilotOpen) {
            res.state = "waiting_for_release";
            res.code = "factory.pilot_hold";
            res.message = "the pilot of " + std::to_string(pilot) + " cells has run; read it, then `factory release --run DIR --author NAME`";
            res.exitCode = 4;
        } else {
            res.state = "incomplete";
            res.code = "factory.uncertain";
            res.exitCode = 3;
        }
    } else if (open == 0) {
        res.state = "done";
        res.exitCode = 0;
    } else {
        res.state = "incomplete";
        res.code = "factory.uncertain";
        res.message = std::to_string(open) + " cells are pending, uncertain or failed; rerun them only with `factory rerun`";
        res.exitCode = 3;
    }
    if (res.state == "paused" || res.state == "stopped" || res.state == "waiting_for_release")
        appendEvent(run, now(), res.state == "waiting_for_release" ? "release_wait" : res.state == "paused" ? "pause" : "stop", 0, 0,
                    res.state, res.code);
    appendEvent(run, now(), "runner_end", 0, 0, res.state, res.code);
    (void)saveJson(run / "status.json", Json(JsonObject{{"state", Json(res.state)}, {"code", Json(res.code)},
                                                        {"message", Json(res.message)}, {"updated_at", Json(now())},
                                                        {"attended", Json(opt.attended)}}));
    (void)writeStatusTsv(run);
    (void)writeRunEnvelope(arm, opt, rt.identity(), now());  // MG-3679: facts only; changes no record and sends nothing
    return res;
}

std::filesystem::path attemptFolder(const std::filesystem::path& runDir, int cell, int attempt) { return attemptDir(runDir, cell, attempt); }

Status writeRunEnvelope(const Arm& arm, const RunOptions& opt, const Json& routeIdentity, std::int64_t now) {
    namespace env = mg::envelope;
    const fs::path& run = opt.runDir;
    auto pin = loadJson(run / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    auto states = cellStates(run);
    if (!states.ok()) return Status(states.error());
    const std::string purpose = (*pin)["purpose"].asString("dev");
    Json label = Json::object();
    label["dialect"] = Json(opt.dialect.empty() ? std::string("unknown") : opt.dialect);
    label["route"] = Json(arm.route);
    label["model"] = Json(arm.model);
    label["cli_version"] = Json(routeIdentity["cli_version"].asString(arm.cliVersion));
    label["effort"] = Json(arm.effort);
    label["flags"] = Json(routeIdentity["flags_sha256"].asString());
    // MG-3654 amendment 006: a pinned sheet names its sha256 in the label (create-v1 stays the bare name).
    label["format_version"] = Json(arm.sheetSha256.empty() ? arm.sheet : arm.sheet + " sha256:" + arm.sheetSha256);
    label["judge_version"] = Json("none");
    label["brief_pool_sha256"] = (*pin)["pool_sha256"];
    JsonArray cells, outcomes;
    for (const auto& row : (*pin)["cells"].asArray())
        cells.push_back(Json(JsonObject{{"cell", Json(std::to_string(row["number"].asInt()))}, {"title", row["title"]}, {"parent_sha256", Json("")}}));
    for (const auto& s : states.value()) {
        std::string state = "pending", code = s.code;
        JsonArray out;
        if (s.state == "replied") {
            state = "delivered";
            if (auto r = loadJson(attemptDir(run, s.number, s.attempt) / "record.json")) {
                const std::string joined = (*r)["joined"]["sha256"].asString();
                out.push_back(Json(joined.empty() ? (*r)["reply_sha256"].asString() : joined));
            }
        } else if (s.state == "refused" || s.state == "failed") {
            state = s.state;
            if (code.empty()) code = "factory." + s.state;
        } else if (s.state == "held") {
            state = "failed";
            if (code.empty()) code = "factory.held";
        }
        if (state == "pending") code.clear();
        outcomes.push_back(Json(JsonObject{{"cell", Json(std::to_string(s.number))}, {"state", Json(state)}, {"code", Json(code)},
                                           {"reason", Json(s.state == "held" || s.state == "uncertain" ? s.state : std::string())},
                                           {"attempt", Json(s.attempt)}, {"output_sha256", Json(out)}, {"alias_of", Json("")}}));
    }
    bool anyOpen = false;
    for (const auto& o : outcomes)
        if (o["state"].asString() == "pending") anyOpen = true;
    const Json build = env::thisBuild(opt.programSha256.empty() ? std::string("unknown") : opt.programSha256);
    auto comp = completion(run);
    Json draft(JsonObject{
        {"driver", Json("factory")},
        {"treatment", Json(purpose == "conformance" ? "conformance" : "gen")},
        {"purpose", Json(purpose)},
        {"study", pin->contains("study") ? (*pin)["study"] : Json()},
        {"label", label},
        {"cells", Json(cells)},
        {"outcomes", Json(outcomes)},
        {"scope", Json(JsonObject{{"factory_arm_label", Json(arm.label)}, {"pilot", (*pin)["pilot"]}, {"pool_schema", (*pin)["pool_schema"]}})},
        {"parameters", Json(JsonObject{{"max_tokens", Json(arm.maxTokens)}, {"wall_limit_s", Json(arm.wallLimitS)},
                                       {"seeds", Json(static_cast<std::int64_t>(cells.size()))}, {"plan_sha256", Json(planSha256(*pin))}})},
        {"builds", Json(JsonObject{{"made", build}, {"scored", build}})},
        {"coverage", Json(JsonObject{{"state", Json(anyOpen ? "INCOMPLETE" : "COMPLETE")}, {"receipt_sha256", Json("")}})},
        {"verdict", Json(JsonObject{{"value", Json(comp.ok() ? completionLine(comp.value()) : std::string("completion unknown"))},
                                    {"reasons", Json::array()}})}});
    if (pin->contains("interleave")) {  // MG-3690: the envelope pins the order
        draft["parameters"]["order_seed"] = (*pin)["interleave"]["order_seed"];
        draft["parameters"]["order_sha256"] = (*pin)["interleave"]["order_sha256"];
    }
    auto done = env::completeDraft(draft, now);
    if (!done.ok()) return Status(done.error());
    return env::writeEnvelope(run, done.value());
}

}  // namespace mg::ai::factory
