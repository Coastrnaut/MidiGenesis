// MG-3629 (F20) and MG-3630 (F21): the experiment lifecycle controller (see
// include/midigenesis/workspace/experiment_controller.h).
#include "midigenesis/workspace/experiment_controller.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <set>
#include <cctype>
#include <system_error>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/title_memory.h"

namespace mg::exper {

namespace fs = std::filesystem;

namespace {

constexpr double kGain = 1e-9;
constexpr double kTarget = 0.90;

bool validId(const std::string& s) {
    if (s.empty() || s.size() > 48) return false;
    for (char c : s)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) return false;
    return true;
}

bool hex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

Error planError(const std::string& code, const std::string& msg) { return Error{code, msg}; }

Json pairJson(const DigestPair& p) {
    Json j = Json::object();
    j["source_sha256"] = p.source;
    j["midi_sha256"] = p.midi;
    return j;
}

bool terminalOk(const std::string& s) { return s == "completed" || s == "refused"; }
bool terminalUnknown(const std::string& s) { return s == "failed" || s == "timeout" || s == "invalid" || s == "unresolved"; }

}  // namespace

const std::set<std::string>& knownPredicates() {
    static const std::set<std::string> k{"dual", "strict", "tie", "loss", "scored", "refused", "no_gain", "contact",
                                         "coverage_loss"};
    return k;
}

Result<Plan> parsePlan(const Json& r) {
    if (!r.isObject() || r["schema"].asString() != "mg.experiment.controller/1")
        return planError("experiment.plan", "expected schema mg.experiment.controller/1");
    static const std::set<std::string> allowed{"schema", "title", "question", "parent", "original", "evidence",
                                               "follow_up", "steps"};
    for (const auto& [k, v] : r.asObject())
        if (!allowed.count(k)) return planError("experiment.plan", "unknown field " + k);
    Plan p;
    p.title = r["title"].asString();
    if (p.title.size() != 3 || !std::all_of(p.title.begin(), p.title.end(), [](char c) { return c >= '0' && c <= '9'; }))
        return planError("experiment.plan", "title must be a three-digit catalogue id");
    p.question = r["question"].asString();
    if (p.question.empty() || p.question.size() > 512) return planError("experiment.plan", "supply a question (1..512)");
    auto pair = [&](const Json& j, DigestPair& out) -> bool {
        out.source = j["source_sha256"].asString();
        out.midi = j["midi_sha256"].asString();
        return j.isObject() && hex64(out.source) && hex64(out.midi);
    };
    if (!pair(r["parent"], p.parent)) return planError("experiment.plan", "parent needs source_sha256 and midi_sha256");
    if (r.contains("original")) {
        DigestPair o;
        if (!pair(r["original"], o)) return planError("experiment.plan", "original needs source_sha256 and midi_sha256");
        p.original = o;
    }
    p.evidence = r["evidence"].asString();
    if (!p.evidence.empty() && !hex64(p.evidence)) return planError("experiment.plan", "evidence must be a SHA-256");
    p.followUp = r["follow_up"].asBool(false);
    const Json& steps = r["steps"];
    if (!steps.isArray() || steps.size() < 1 || steps.size() > 256) return planError("experiment.plan", "provide 1..256 steps");
    std::map<std::string, std::size_t> index;
    for (const auto& s : steps.asArray()) {
        if (!s.isObject()) return planError("experiment.plan", "a step must be an object");
        static const std::set<std::string> fields{"id", "when", "required", "control", "expect", "group", "input_sha256", "audio"};
        for (const auto& [k, v] : s.asObject())
            if (!fields.count(k)) return planError("experiment.plan", "unknown step field " + k);
        Node n;
        n.id = s["id"].asString();
        if (!validId(n.id)) return planError("experiment.plan", "invalid step id");
        if (index.count(n.id)) return planError("experiment.duplicate", "duplicate step id " + n.id);
        n.required = s["required"].asBool(true);
        n.control = s["control"].asBool(false);
        n.expect = s["expect"].asString();
        if (!n.expect.empty() && !knownPredicates().count(n.expect))
            return planError("experiment.predicate", "unknown expectation " + n.expect);
        n.group = s["group"].asString();
        n.inputDigest = s["input_sha256"].asString();
        if (!n.inputDigest.empty() && !hex64(n.inputDigest)) return planError("experiment.plan", "input_sha256 must be a SHA-256");
        n.audio = s["audio"].asBool(false);
        if (s.contains("when")) {
            if (!s["when"].isArray()) return planError("experiment.plan", "when lists parent edges");
            for (const auto& e : s["when"].asArray()) {
                Edge edge;
                edge.parent = e["step"].asString();
                edge.predicate = e["predicate"].asString();
                edge.polarity = e["polarity"].asBool(true);
                if (!knownPredicates().count(edge.predicate))
                    return planError("experiment.predicate", "unknown predicate " + edge.predicate);
                n.when.push_back(edge);
            }
        }
        index[n.id] = p.nodes.size();
        p.nodes.push_back(std::move(n));
    }
    for (const auto& n : p.nodes)
        for (const auto& e : n.when)
            if (!index.count(e.parent)) return planError("experiment.dangling", n.id + " depends on unknown step " + e.parent);
    // Kahn's algorithm: every step must be reachable without a cycle.
    std::map<std::string, int> indeg;
    for (const auto& n : p.nodes) indeg[n.id] = static_cast<int>(n.when.size());
    std::vector<std::string> queue;
    for (const auto& n : p.nodes)
        if (indeg[n.id] == 0) queue.push_back(n.id);
    std::size_t seen = 0;
    while (!queue.empty()) {
        const std::string cur = queue.back();
        queue.pop_back();
        ++seen;
        for (const auto& n : p.nodes)
            for (const auto& e : n.when)
                if (e.parent == cur && --indeg[n.id] == 0) queue.push_back(n.id);
    }
    if (seen != p.nodes.size()) return planError("experiment.cycle", "the step graph has a cycle");
    p.raw = r;
    p.digest = digestOf(r);
    return p;
}

Json observationJson(const Observation& o) {
    Json j = Json::object();
    j["state"] = o.state;
    Json preds = Json::array();
    for (const auto& s : o.predicates) preds.push(s);
    j["predicates"] = preds;
    j["scored"] = o.scored;
    if (o.scored) {
        j["chart"] = o.chart;
        j["midi"] = o.midi;
        j["chart_delta"] = o.chartDelta;
        j["midi_delta"] = o.midiDelta;
        j["source_sha256"] = o.sourceSha;
        j["midi_sha256"] = o.midiSha;
    }
    j["eligible"] = o.eligible;
    j["strict"] = o.strict;
    j["cause"] = o.cause;
    j["measurement_excluded"] = o.measurementExcluded;
    if (o.editSize.isObject()) j["edit_size"] = o.editSize;  // decision 144: reporting only
    if (o.audibility.isObject()) j["audibility"] = o.audibility;  // MG-3629 amendment 001
    j["detail"] = o.detail;
    return j;
}

Observation observationFrom(const Json& j) {
    Observation o;
    o.state = j["state"].asString();
    for (const auto& s : j["predicates"].isArray() ? j["predicates"].asArray() : JsonArray{}) o.predicates.insert(s.asString());
    o.scored = j["scored"].asBool();
    o.chart = j["chart"].asDouble();
    o.midi = j["midi"].asDouble();
    o.chartDelta = j["chart_delta"].asDouble();
    o.midiDelta = j["midi_delta"].asDouble();
    o.sourceSha = j["source_sha256"].asString();
    o.midiSha = j["midi_sha256"].asString();
    o.eligible = j["eligible"].asBool();
    o.strict = j["strict"].asBool();
    o.cause = j["cause"].asString();
    o.measurementExcluded = j["measurement_excluded"].asBool();
    if (j["edit_size"].isObject()) o.editSize = j["edit_size"];
    if (j["audibility"].isObject()) o.audibility = j["audibility"];
    o.detail = j["detail"];
    return o;
}

void audibilityRefusal(Observation& o) {
    if (o.state != "completed") return;
    const Json& rec = o.audibility.isObject() ? o.audibility
                      : o.detail.isObject() && o.detail["audibility"].isObject() ? o.detail["audibility"] : o.audibility;
    if (!rec.isObject() || rec["outcome"].asString() == "ok") return;
    const JsonArray empty;
    const JsonArray& notes = rec["notes"].isArray() ? rec["notes"].asArray() : empty;
    const Json* first = nullptr;
    std::int64_t cells = 0;
    for (const auto& n : notes)
        if (n["status"].asString("refused") != "proven") {
            ++cells;
            if (!first) first = &n;
        }
    if (cells == 0) cells = rec["new_low_notes"].asInt();
    std::string cause = "experiment.audibility: " + std::to_string(cells) +
                        " velocity cell(s) without a passing MG-3627 guard";
    if (first)
        cause += "; first " + (*first)["track"].asString() + " key " + std::to_string((*first)["key"].asInt()) +
                 " velocity " + std::to_string((*first)["velocity"].asInt()) + " at tick " +
                 std::to_string((*first)["tick"].asInt());
    else if (!rec["reason"].asString().empty())
        cause += "; " + rec["reason"].asString();
    if (rec.isObject() && !o.audibility.isObject()) o.audibility = rec;
    o.state = "refused";
    o.eligible = false;
    o.strict = false;
    o.cause = cause;
}

// ---- leases --------------------------------------------------------------------------------------------------------
namespace {
fs::path leasePath(const fs::path& root, const std::string& title) { return root / "leases" / (title + ".json"); }
std::string leaseLockName(const fs::path& root) {
    return "midigenesis-exper-lease-" + sha256Hex(pathToGenericUtf8(fs::absolute(root))).substr(0, 24);
}
Json leaseJson(const Lease& l) {
    Json j = Json::object();
    j["schema"] = "mg.experiment.lease/1";
    j["title"] = l.title;
    j["holder"] = l.holder;
    j["generation"] = l.generation;
    j["renewed"] = l.renewed;
    j["released"] = l.released;
    return j;
}
Lease leaseFrom(const Json& j) {
    Lease l;
    l.title = j["title"].asString();
    l.holder = j["holder"].asString();
    l.generation = j["generation"].asInt();
    l.renewed = j["renewed"].asDouble();
    l.released = j["released"].asBool();
    return l;
}
}  // namespace

Result<std::optional<Lease>> readLease(const fs::path& root, const std::string& title) {
    std::error_code ec;
    const auto path = leasePath(root, title);
    if (!fs::exists(path, ec)) return std::optional<Lease>{};
    auto j = readJson(path);
    if (!j.ok()) return j.error();
    return std::optional<Lease>{leaseFrom(j.value())};
}

Result<Lease> takeLease(const fs::path& root, const std::string& title, const std::string& holder, double now, double ttl) {
    platform::NamedProcessLock lock(leaseLockName(root));
    if (!lock.acquire(true)) return Error{"experiment.lease_lock", "cannot take the lease lock"};
    auto cur = readLease(root, title);
    if (!cur.ok()) return cur.error();
    Lease next;
    next.title = title;
    next.holder = holder;
    next.renewed = now;
    if (cur.value()) {
        const Lease& l = *cur.value();
        const bool live = !l.released && (now - l.renewed) < ttl;
        if (l.holder != holder && live)
            return Error{"experiment.lease_held", "title " + title + " is leased by " + l.holder + " (generation " +
                                                      std::to_string(l.generation) + ")"};
        next.generation = (l.holder == holder && !l.released) ? l.generation : l.generation + 1;
    } else {
        next.generation = 1;
    }
    auto w = writeJson(leasePath(root, title), leaseJson(next));
    if (!w.ok()) return w.error();
    return next;
}

Status releaseLease(const fs::path& root, const std::string& title, const std::string& holder) {
    platform::NamedProcessLock lock(leaseLockName(root));
    if (!lock.acquire(true)) return Status::fail("experiment.lease_lock", "cannot take the lease lock");
    auto cur = readLease(root, title);
    if (!cur.ok()) return cur.error();
    if (!cur.value() || cur.value()->holder != holder) return Status::fail("experiment.lease_not_held", "lease not held by " + holder);
    Lease l = *cur.value();
    l.released = true;
    return writeJson(leasePath(root, title), leaseJson(l));
}

// ---- controller ----------------------------------------------------------------------------------------------------
Controller::Controller(fs::path workspace, Executor& executor, RunOptions options)
    : ws_(std::move(workspace)), exec_(executor), opt_(std::move(options)) {}

namespace {

struct Ctx {
    const Plan& plan;
    std::map<std::string, NodeStatus> st;
    std::map<std::string, Observation> obs;  // completed or refused observations (owner nodes)
    std::map<std::string, std::size_t> idx;
};

Status checkPlanned(const fs::path& ws, const Plan& p) {
    std::error_code ec;
    if (fs::exists(ws / "plan.json", ec)) {
        auto have = readJson(ws / "plan.json");
        if (!have.ok()) return have.error();
        if (digestOf(have.value()) != p.digest) {
            auto parsed = parsePlan(have.value());
            if (parsed.ok() && !(parsed.value().parent == p.parent))
                return Status::fail("experiment.stale_parent", "the workspace was planned for another parent; use a fresh workspace");
            return Status::fail("experiment.stale_plan", "the workspace holds a different plan; use a fresh workspace");
        }
    }
    return okStatus();
}

std::string predicateTruth(const Observation& o, const Edge& e) {
    const bool has = o.predicates.count(e.predicate) > 0;
    return (has == e.polarity) ? "true" : "false";
}

Json receiptBody(const Plan& p, const Node& n, const Observation& o) {
    Json r = Json::object();
    r["schema"] = "mg.experiment.receipt/1";
    r["title"] = p.title;
    r["plan_sha256"] = p.digest;
    r["step"] = n.id;
    r["input_sha256"] = n.inputDigest;
    r["observation"] = observationJson(o);
    r["receipt_sha256"] = digestOf(r);
    return r;
}

// A receipt is complete and verified when it reads back, its own digest matches and it belongs to this plan and input.
bool receiptVerifies(const Result<Json>& r, const Plan& p, const Node& n) {
    return r.ok() && r.value()["receipt_sha256"].asString() == digestOf(without(r.value(), "receipt_sha256")) &&
           r.value()["plan_sha256"].asString() == p.digest && r.value()["input_sha256"].asString() == n.inputDigest;
}

}  // namespace

Status Controller::plan(const Plan& p) {
    std::error_code ec;
    fs::create_directories(ws_, ec);
    auto stale = checkPlanned(ws_, p);
    if (!stale.ok()) return stale;
    auto w = writeJsonOnce(ws_ / "plan.json", p.raw);
    if (!w.ok()) return w;
    if (!fs::exists(ws_ / "run.json", ec)) {
        Json run = Json::object();
        run["schema"] = "mg.experiment.run/1";
        run["title"] = p.title;
        run["plan_sha256"] = p.digest;
        run["parent"] = pairJson(p.parent);
        run["state"] = "queued";
        run["stop"] = "";
        return writeJson(ws_ / "run.json", run);
    }
    return okStatus();
}

Result<RunSummary> Controller::run(const Plan& p) {
    auto planned = plan(p);
    if (!planned.ok()) return planned.error();
    const Clock clock = opt_.clock ? opt_.clock : Clock([] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    });
    const double start = clock();
    auto prior = readJson(ws_ / "run.json");
    if (!prior.ok()) return prior.error();
    Json runRec = prior.value();
    const std::string runId = !opt_.runId.empty() ? opt_.runId
                                                  : "run-" + p.digest.substr(0, 16) + "-" +
                                                        sha256Hex(pathToGenericUtf8(fs::absolute(ws_))).substr(0, 8);
    // One writer per title across workspaces.
    std::int64_t generation = 0;
    if (!opt_.catalogueRoot.empty()) {
        auto lease = takeLease(opt_.catalogueRoot, p.title, runId, clock(), opt_.leaseTtlSeconds);
        if (!lease.ok()) return lease.error();
        generation = lease.value().generation;
    }
    runRec["run_id"] = runId;
    runRec["lease_generation"] = generation;
    if (!opt_.catalogueRoot.empty()) {  // MG-3629 amendment 001: credit is counted once per title in the catalogue
        std::error_code cec;
        runRec["catalogue_root"] = pathToUtf8(fs::absolute(opt_.catalogueRoot, cec));
    }
    // 9A: one route per run, read from and written to the title memory so it survives restarts.
    std::string route = runRec["route"].asString();
    if (!opt_.memoryRoot.empty()) {
        std::error_code aec;
        runRec["memory_root"] = pathToUtf8(fs::absolute(opt_.memoryRoot, aec));  // credit re-reads revocations here
        memory::Store store(opt_.memoryRoot);
        memory::CheckRequest req;
        req.title = p.title;
        req.question = p.question;
        req.parent = memory::Pair{p.parent.source, p.parent.midi};
        req.evidence = p.evidence;
        req.followUp = p.followUp;
        req.attempt = runId;
        auto d = store.openRoute(req);
        if (!d.ok()) return d.error();
        if (d.value().decision == "refused") {
            runRec["state"] = "retained";
            runRec["stop"] = "9A refused: " + d.value().code;
            runRec["memory"] = memory::decisionJson(d.value());
            auto w = writeJson(ws_ / "run.json", runRec);
            if (!w.ok()) return w.error();
            if (!opt_.catalogueRoot.empty()) (void)releaseLease(opt_.catalogueRoot, p.title, runId);
            RunSummary s;
            s.state = "retained";
            s.stop = runRec["stop"].asString();
            s.decision = "retain";
            for (const auto& n : p.nodes) s.nodes.push_back({n.id, "pending", "not run: 9A refused", "", false});
            return s;
        }
        route = d.value().route;
        runRec["route"] = route;
        runRec["memory_as"] = d.value().as;
    }

    Ctx c{p, {}, {}, {}};
    for (std::size_t i = 0; i < p.nodes.size(); ++i) {
        c.idx[p.nodes[i].id] = i;
        c.st[p.nodes[i].id] = NodeStatus{p.nodes[i].id, "pending", "", "", false};
    }
    RunSummary sum;
    std::error_code ec;
    fs::create_directories(ws_ / "receipts", ec);
    // Exact resume: reuse every valid receipt of this plan; a receipt that no longer verifies is moved aside and its
    // step runs again.
    for (const auto& n : p.nodes) {
        const auto file = ws_ / "receipts" / (n.id + ".json");
        if (!fs::exists(file, ec)) continue;
        auto r = readJson(file);
        const bool good = receiptVerifies(r, p, n);
        if (!good) {
            fs::create_directories(ws_ / "quarantine", ec);
            fs::rename(file, ws_ / "quarantine" / (n.id + "." + std::to_string(static_cast<long long>(clock() * 1000)) + ".json"), ec);
            c.st[n.id].reason = "experiment.stale_receipt: evaluated again";
            continue;
        }
        Observation o = observationFrom(r.value()["observation"]);
        c.obs[n.id] = o;
        c.st[n.id].state = o.state;
        c.st[n.id].reason = o.cause;
        c.st[n.id].reused = true;
        ++sum.reused;
    }
    // FR-8, SC-4: the last good pointer. run.json names the newest step whose receipt is complete and verified
    // (`last_good`). A resume restores from it: when its receipt still verifies the run restarts there; when it no
    // longer does (it was moved aside above), the pointer falls back to the latest step in declared order whose receipt
    // verifies, or to none. `restored_from` records the restore point; result.json is unaffected.
    if (const std::string priorGood = runRec["last_good"].asString(); !priorGood.empty()) {
        std::string restored;
        if (c.st.count(priorGood) && c.st[priorGood].reused) {
            restored = priorGood;
        } else {
            for (auto it = p.nodes.rbegin(); it != p.nodes.rend(); ++it)
                if (c.st[it->id].reused) { restored = it->id; break; }
        }
        runRec["last_good"] = restored;
        runRec["restored_from"] = restored;
    }

    std::mutex mu;
    auto saveRun = [&](const std::string& state, const std::string& stop) {
        Json nodes = Json::object();
        for (const auto& n : p.nodes) {
            const auto& s = c.st[n.id];
            Json j = Json::object();
            j["state"] = s.state;
            j["reason"] = s.reason;
            if (!s.alias.empty()) j["alias"] = s.alias;
            nodes[n.id] = j;
        }
        runRec["nodes"] = nodes;
        runRec["state"] = state;
        runRec["stop"] = stop;
        return writeJson(ws_ / "run.json", runRec);
    };
    {
        auto w = saveRun("running", "");
        if (!w.ok()) return w.error();
    }
    const fs::path cancelFile = ws_ / "cancel";
    const bool cancelBefore = fs::exists(cancelFile, ec) && runRec["cancel_seen"].asBool();
    auto cancelled = [&] {
        if (cancelRequested.load()) return true;
        std::error_code e2;
        return fs::exists(cancelFile, e2);
    };
    if (cancelBefore) {
        fs::remove(cancelFile, ec);  // an honoured cancel does not stop the resumed run
        runRec.mutObject().erase("cancel_seen");
    }
    FixedProbe plenty;
    plenty.value.cpuLoad = 0.0;
    plenty.value.memoryBytes = 64ll << 30;
    plenty.value.scratchFreeBytes = 1ll << 40;
    plenty.value.tokenFree = true;
    ResourceProbe& probe = opt_.probe ? *opt_.probe : static_cast<ResourceProbe&>(plenty);
    Json stepMetrics = Json::object();
    double firstEligible = -1;
    const auto cpuStart = platform::processCpuTimes();
    std::mutex audioMu;
    AudioLease audioLease;
    std::string stop;
    int completedHere = 0;
    for (const auto& [id, s] : c.st)
        if (terminalOk(s.state)) ++completedHere;
    int active = 0, activeAudio = 0;

    auto ownerOf = [&](const std::string& id) -> std::string {
        const auto& s = c.st[id];
        return s.state == "alias" ? s.alias : id;
    };
    // Resolves pending steps whose parents are settled; returns the ready wave in declared order.
    auto resolve = [&]() {
        std::vector<std::string> ready;
        bool changed = true;
        while (changed) {
            changed = false;
            ready.clear();
            for (const auto& n : p.nodes) {
                auto& s = c.st[n.id];
                if (s.state != "pending") continue;
                bool wait = false, skip = false, unknown = false;
                std::string why;
                for (const auto& e : n.when) {
                    const std::string own = ownerOf(e.parent);
                    const std::string ps = c.st[own].state;
                    if (ps == "pending" || ps == "running") { wait = true; continue; }
                    if (ps == "skipped") { skip = true; why += e.parent + " skipped; "; continue; }
                    if (terminalUnknown(ps)) { unknown = true; why += e.parent + " " + ps + " (unknown); "; continue; }
                    if (predicateTruth(c.obs[own], e) == "false") {
                        skip = true;
                        why += e.parent + (e.polarity ? " did not show " : " showed ") + e.predicate + "; ";
                    }
                }
                if (unknown) {
                    s.state = "unresolved";
                    s.reason = "unknown condition: " + why;
                    changed = true;
                } else if (wait) {
                    continue;
                } else if (skip) {
                    s.state = "skipped";
                    s.reason = "verified false: " + why;
                    changed = true;
                } else {
                    ready.push_back(n.id);
                }
            }
        }
        return ready;
    };

    while (true) {
        auto ready = resolve();
        if (ready.empty()) break;
        // Aliases: an equal input digest shares the first declared evaluation (already evaluated or in this wave).
        std::vector<std::string> todo;
        std::map<std::string, std::string> byDigest;
        for (const auto& n : p.nodes)
            if (!n.inputDigest.empty() && terminalOk(c.st[n.id].state) && !byDigest.count(n.inputDigest))
                byDigest[n.inputDigest] = n.id;
        for (const auto& id : ready) {
            const Node& n = p.nodes[c.idx[id]];
            if (!n.inputDigest.empty() && byDigest.count(n.inputDigest) && byDigest[n.inputDigest] != id) {
                c.st[id].state = "alias";
                c.st[id].alias = byDigest[n.inputDigest];
                continue;
            }
            if (!n.inputDigest.empty()) byDigest[n.inputDigest] = id;
            todo.push_back(id);
        }
        // Aliases of steps evaluated in this wave are settled after the wave; aliases of settled steps already are.
        if (todo.empty()) continue;
        if (cancelled()) { stop = "cancelled"; break; }
        if (opt_.budgetSeconds > 0 && clock() - start >= opt_.budgetSeconds - opt_.reserveSeconds) { stop = "budget"; break; }
        const Admission adm = admit(opt_.limits, probe.sample(), completedHere);
        if (adm.workers == 0) { stop = "paused: " + adm.reason; break; }
        std::size_t next = 0;
        auto worker = [&](int maxItems) {
            for (int done = 0; maxItems < 0 || done < maxItems; ++done) {
                std::string id;
                {
                    std::lock_guard<std::mutex> g(mu);
                    if (!stop.empty() || next >= todo.size()) return;
                    if (cancelled()) { stop = "cancelled"; return; }
                    if (opt_.stopAfterEvaluations > 0 && sum.evaluated >= opt_.stopAfterEvaluations) { stop = "interrupted"; return; }
                    if (opt_.budgetSeconds > 0 && clock() - start >= opt_.budgetSeconds - opt_.reserveSeconds) { stop = "budget"; return; }
                    id = todo[next++];
                    c.st[id].state = "running";
                    ++sum.evaluated;
                    ++active;
                    sum.maxConcurrent = std::max(sum.maxConcurrent, active);
                }
                const Node& n = p.nodes[c.idx[id]];
                std::unique_ptr<std::lock_guard<std::mutex>> audioHold;
                if (n.audio) {
                    audioHold = std::make_unique<std::lock_guard<std::mutex>>(audioMu);
                    audioLease.acquire();
                    std::lock_guard<std::mutex> g(mu);
                    ++activeAudio;
                    sum.maxConcurrentAudio = std::max(sum.maxConcurrentAudio, activeAudio);
                }
                Observation o = exec_.evaluate(p, n);
                audibilityRefusal(o);  // MG-3629 amendment 001 (FR-3): before the limits and the receipt
                if (n.audio) {
                    {
                        std::lock_guard<std::mutex> g(mu);
                        --activeAudio;
                    }
                    audioLease.release();
                    audioHold.reset();
                }
                if (o.state == "completed" && opt_.limits.stepWallSeconds > 0 && o.seconds > opt_.limits.stepWallSeconds) {
                    o.state = "timeout";
                    o.cause = "limit.wall_seconds";
                } else if (o.state == "completed" && opt_.limits.stepPeakBytes > 0 && o.peakBytes > opt_.limits.stepPeakBytes) {
                    o.state = "failed";
                    o.cause = "limit.memory";
                }
                if (o.state == "refused") o.predicates.insert("refused");
                std::lock_guard<std::mutex> g(mu);
                --active;
                if (terminalOk(o.state)) {
                    const fs::path receipt = ws_ / "receipts" / (id + ".json");
                    auto w = writeJsonOnce(receipt, receiptBody(p, n, o));
                    if (!w.ok()) {
                        o.state = "failed";
                        o.cause = "receipt write: " + w.error().code;
                    } else if (receiptVerifies(readJson(receipt), p, n)) {
                        runRec["last_good"] = id;  // FR-8: moves only after the receipt reads back and verifies
                    } else {
                        o.state = "failed";
                        o.cause = "receipt readback: the written receipt does not verify";
                    }
                } else {
                    // Failure records are kept beside the receipts and never reused.
                    (void)writeJson(ws_ / "receipts" / (id + ".failed-" + std::to_string(sum.evaluated) + ".json"),
                                    receiptBody(p, n, o));
                }
                c.st[id].state = o.state;
                c.st[id].reason = o.cause;
                {
                    Json m = Json::object();
                    m["seconds"] = o.seconds;
                    m["cached"] = o.cached;
                    m["scratch_bytes"] = o.scratchBytes;
                    m["peak_bytes"] = o.peakBytes;
                    stepMetrics[id] = m;
                    if (o.eligible && firstEligible < 0) firstEligible = clock() - start;
                }
                if (terminalOk(o.state)) {
                    c.obs[id] = o;
                    ++completedHere;
                }
                (void)saveRun("running", "");
            }
        };
        int workers = adm.workers;
        if (adm.reason == "serial start" && todo.size() > 1) {
            // The first result is always serial; then admission is measured again.
            worker(1);
            if (stop.empty()) {
                const Admission again = admit(opt_.limits, probe.sample(), completedHere);
                workers = again.workers;
                if (workers == 0) stop = "paused: " + again.reason;
            }
        }
        workers = std::min<int>(workers, static_cast<int>(todo.size() - std::min(next, todo.size())));
        if (!stop.empty() || workers <= 0) {
        } else if (workers == 1) {
            worker(-1);
        } else {
            std::vector<std::thread> pool;
            for (int i = 0; i < workers; ++i) pool.emplace_back(worker, -1);
            for (auto& t : pool) t.join();
        }
        for (const auto& id : todo)
            if (c.st[id].state == "running") c.st[id].state = "pending";  // never dispatched after a stop
        if (!stop.empty()) break;
    }
    // A timed-out or failed step is retried by the next resume; until then its dependants stay unresolved.

    // ---- decision --------------------------------------------------------------------------------------------------
    auto settledState = [&](const std::string& id) { return c.st[ownerOf(id)].state; };
    std::vector<std::string> unresolved, failed, pending, controlProblems;
    for (const auto& n : p.nodes) {
        const std::string s = settledState(n.id);
        if (!n.required) continue;
        if (s == "pending" || s == "running") pending.push_back(n.id);
        else if (s == "failed" || s == "timeout" || s == "invalid") failed.push_back(n.id);
        else if (s == "unresolved") unresolved.push_back(n.id);
    }
    for (const auto& n : p.nodes) {
        if (!n.control || n.expect.empty()) continue;
        const std::string own = ownerOf(n.id);
        if (terminalOk(c.st[own].state) && !c.obs[own].predicates.count(n.expect))
            controlProblems.push_back(n.id + " did not show its expected " + n.expect);
    }
    const bool closed = pending.empty() && failed.empty() && unresolved.empty() && controlProblems.empty();

    struct Rank {
        std::string id;
        double lo, total;
    };
    std::vector<Rank> pool;
    std::set<std::string> openGroups;
    for (const auto& n : p.nodes)
        if (!n.group.empty() && !terminalOk(settledState(n.id)) && settledState(n.id) != "skipped") openGroups.insert(n.group);
    // A selectable alias of a diagnostic control ranks under its own id with the control's proof; any other alias
    // shares its owner's place.
    std::map<std::string, Observation> rankObs;
    for (const auto& n : p.nodes) {
        if (n.control) continue;
        std::string from = n.id;
        if (c.st[n.id].state == "alias") {
            const std::string own = c.st[n.id].alias;
            if (!p.nodes[c.idx[own]].control) continue;
            from = own;
        }
        if (!n.group.empty() && openGroups.count(n.group)) continue;  // a linked group with an unresolved member
        auto it = c.obs.find(from);
        if (it == c.obs.end() || it->second.state != "completed" || !it->second.scored || !it->second.eligible) continue;
        if (it->second.measurementExcluded) continue;
        rankObs[n.id] = it->second;
        pool.push_back({n.id, std::min(it->second.chartDelta, it->second.midiDelta), it->second.chartDelta + it->second.midiDelta});
    }
    std::sort(pool.begin(), pool.end(), [](const Rank& a, const Rank& b) {
        if (a.lo != b.lo) return a.lo > b.lo;
        if (a.total != b.total) return a.total > b.total;
        return a.id < b.id;
    });
    Json ranking = Json::array();
    std::set<std::string> seenMidi;
    std::string proposal;
    for (const auto& r : pool) {
        const Observation& o = rankObs[r.id];
        if (!seenMidi.insert(o.midiSha).second) continue;
        ranking.push(r.id);
        // Strict is recomputed on the unrounded values, never taken from a flag alone.
        const bool strict = o.chart > kTarget && o.chartDelta > kGain && o.midiDelta > kGain;
        if (proposal.empty() && strict && o.strict) proposal = r.id;
    }

    std::string state, decision = "retain";
    if (!stop.empty()) {
        state = "paused";
        if (stop == "cancelled") runRec["cancel_seen"] = true;
    } else if (!closed) {
        state = "failed";
        stop = "required set not closed";
    } else {
        stop = "required set closed";
        state = proposal.empty() ? "retained" : "completed";
        decision = proposal.empty() ? "retain" : "propose";
    }

    Json result = Json::object();
    result["schema"] = "mg.experiment.controller.result/1";
    result["title"] = p.title;
    result["plan_sha256"] = p.digest;
    result["rules_stamp"] = opt_.rulesStamp.empty() ? std::string(kRulesStamp) : opt_.rulesStamp;
    result["question"] = p.question;
    result["parent"] = pairJson(p.parent);
    if (p.original) result["original"] = pairJson(*p.original);
    Json nodes = Json::array();
    for (const auto& n : p.nodes) {
        const auto& s = c.st[n.id];
        Json j = Json::object();
        j["id"] = n.id;
        j["state"] = s.state;
        j["reason"] = s.reason;
        j["required"] = n.required;
        j["control"] = n.control;
        if (!n.group.empty()) j["group"] = n.group;
        if (!s.alias.empty()) j["alias"] = s.alias;
        auto it = c.obs.find(n.id);
        if (it != c.obs.end()) {
            Json oj = observationJson(it->second);
            oj.mutObject().erase("detail");
            j["observation"] = oj;
        }
        nodes.push(j);
    }
    result["steps"] = nodes;
    result["ranking"] = ranking;
    result["required_closed"] = closed;
    auto arr = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& s : v) a.push(s);
        return a;
    };
    result["pending"] = arr(pending);
    result["failed"] = arr(failed);
    result["unresolved"] = arr(unresolved);
    result["control_problems"] = arr(controlProblems);
    result["decision"] = decision;
    result["proposal"] = proposal.empty() ? Json() : Json(proposal);
    result["pointer_changed"] = false;
    result["state"] = state;
    result["stop"] = stop;
    {
        auto w = writeJson(ws_ / "result.json", result);
        if (!w.ok()) return w.error();
    }
    if (!proposal.empty()) {
        const Observation& o = rankObs[proposal];
        Json prop = Json::object();
        prop["schema"] = "mg.experiment.proposal/1";
        prop["title"] = p.title;
        prop["plan_sha256"] = p.digest;
        prop["step"] = proposal;
        prop["pair"] = pairJson(DigestPair{o.sourceSha, o.midiSha});
        prop["parent"] = pairJson(p.parent);
        if (p.original) prop["original"] = pairJson(*p.original);
        prop["rules_stamp"] = opt_.rulesStamp.empty() ? std::string(kRulesStamp) : opt_.rulesStamp;
        prop["acceptance"] = "pending";  // F19 decides; the controller never changes a pointer
        auto w = writeJson(ws_ / "proposal.json", prop);
        if (!w.ok()) return w.error();
    }
    // Measurements of this process (never part of result.json, which stays byte-identical across runs).
    {
        const auto cpuEnd = platform::processCpuTimes();
        Json m = Json::object();
        m["schema"] = "mg.experiment.metrics/1";
        m["title"] = p.title;
        m["plan_sha256"] = p.digest;
        m["wall_seconds"] = clock() - start;
        m["cpu_seconds"] = (cpuEnd.userSeconds + cpuEnd.kernelSeconds) - (cpuStart.userSeconds + cpuStart.kernelSeconds);
        m["cpu_scope"] = "this process";
        m["evaluated"] = sum.evaluated;
        m["reused_receipts"] = sum.reused;
        m["max_concurrent"] = sum.maxConcurrent;
        m["first_eligible_seconds"] = firstEligible < 0 ? Json() : Json(firstEligible);
        m["steps"] = stepMetrics;
        m["stop"] = stop;
        // One file per process, so a resumed run keeps the earlier segment's measurements.
        int n = 1;
        while (fs::exists(ws_ / ("metrics-" + std::to_string(n) + ".json"), ec)) ++n;
        (void)writeJson(ws_ / ("metrics-" + std::to_string(n) + ".json"), m);
    }
    runRec["decision"] = decision;
    {
        auto w = saveRun(state, stop);
        if (!w.ok()) return w.error();
    }
    // 9A bookkeeping: a closed run closes its route once; an interrupted or failed run leaves it open (resume).
    if (!opt_.memoryRoot.empty() && !route.empty() && (state == "completed" || state == "retained") &&
        !runRec["route_closed"].asBool()) {
        memory::Store store(opt_.memoryRoot);
        auto cl = store.close(p.title, route, proposal.empty() ? "zero_gain" : "gain", "experiment " + p.digest.substr(0, 16));
        if (!cl.ok()) return cl.error();
        runRec["route_closed"] = true;
        (void)writeJson(ws_ / "run.json", runRec);
    }
    if (!opt_.catalogueRoot.empty() && state != "paused") (void)releaseLease(opt_.catalogueRoot, p.title, runId);

    sum.state = state;
    sum.stop = stop;
    sum.decision = decision;
    for (const auto& n : p.nodes) sum.nodes.push_back(c.st[n.id]);
    sum.result = result;
    return sum;
}

Result<Json> status(const fs::path& ws) { return readJson(ws / "run.json"); }

Status cancel(const fs::path& ws) {
    std::error_code ec;
    if (!fs::exists(ws / "run.json", ec)) return Status::fail("experiment.unknown_workspace", "no run in this workspace");
    Json j = Json::object();
    j["schema"] = "mg.experiment.cancel/1";
    return writeJson(ws / "cancel", j);
}

Result<Json> inspect(const fs::path& ws) {
    auto run = readJson(ws / "run.json");
    if (!run.ok()) return run.error();
    auto planJ = readJson(ws / "plan.json");
    if (!planJ.ok()) return planJ.error();
    auto p = parsePlan(planJ.value());
    if (!p.ok()) return p.error();
    const Json& r = run.value();
    Json out = Json::object();
    out["schema"] = "mg.experiment.inspect/1";
    out["title"] = p.value().title;
    out["state"] = r["state"];
    out["stop"] = r["stop"];
    Json pend = Json::array(), unres = Json::array(), fail = Json::array();
    bool allResolved = true;
    for (const auto& n : p.value().nodes) {
        std::string s = r["nodes"][n.id]["state"].asString();
        if (s.empty()) s = "pending";
        if (s == "alias") s = r["nodes"][r["nodes"][n.id]["alias"].asString()]["state"].asString();
        if (s == "pending" || s == "running") pend.push(n.id);
        if (s == "unresolved") unres.push(n.id);
        if (s == "failed" || s == "timeout" || s == "invalid") fail.push(n.id);
        if (n.required && !(s == "completed" || s == "refused" || s == "skipped")) allResolved = false;
    }
    out["pending"] = pend;
    out["unresolved"] = unres;
    out["failed"] = fail;
    const std::string st = r["state"].asString();
    out["complete"] = allResolved && (st == "completed" || st == "retained");
    return out;
}

Result<Verdict> parseVerdict(const Json& j) {
    // mg.accept.verdict/1 as scripts/experiments/review/accept.py (MG-3628) writes it: verdict "strict pass",
    // "retained reference", "inconclusive", "pending" or "error"; the final pair under hashes.final; the gains as
    // records[] {reference parent|original, delta {chart, midi}}; sound {decision pending|not_required}; rules_stamp.
    if (j["schema"].asString() != "mg.accept.verdict/1") return Error{"experiment.verdict", "expected mg.accept.verdict/1"};
    Verdict v;
    v.title = j["title"].asString();
    std::string kind = j["verdict"].asString();
    for (auto& ch : kind)
        if (ch == ' ') ch = '_';
    static const std::set<std::string> kinds{"strict_pass", "retained_reference", "inconclusive", "pending", "error"};
    if (!kinds.count(kind)) return Error{"experiment.verdict", "unknown verdict " + j["verdict"].asString()};
    v.verdict = kind;
    v.sound = j["sound"].isObject() ? j["sound"]["decision"].asString("pending") : j["sound"].asString("pending");
    v.rulesStamp = j["rules_stamp"].asString();
    for (const auto& c : j["causes"].isArray() ? j["causes"].asArray() : JsonArray{}) v.causes.push_back(c.asString());
    v.pair.source = j["hashes"]["final"]["source"].asString();
    v.pair.midi = j["hashes"]["final"]["midi"].asString();
    if (v.verdict == "strict_pass") {
        // Never trust the label alone: both gains against the parent and against O must be above the floor.
        int seen = 0;
        for (const auto& r : j["records"].isArray() ? j["records"].asArray() : JsonArray{}) {
            const std::string ref = r["reference"].asString();
            if (ref != "parent" && ref != "original") continue;
            ++seen;
            if (!(r["delta"]["chart"].asDouble() > kGain && r["delta"]["midi"].asDouble() > kGain))
                return Error{"experiment.verdict", "strict pass without both gains against the " + ref};
        }
        if (seen != 2) return Error{"experiment.verdict", "strict pass without records against the parent and O"};
    }
    return v;
}

bool stampCovers(const std::string& verdictStamp, const std::string& requiredStamp) {
    auto parts = [](const std::string& s) {
        std::set<std::string> out;
        std::size_t b = 0;
        while (b <= s.size()) {
            const auto e = s.find('+', b);
            const std::string p = s.substr(b, e == std::string::npos ? std::string::npos : e - b);
            if (!p.empty()) out.insert(p);
            if (e == std::string::npos) break;
            b = e + 1;
        }
        return out;
    };
    const auto have = parts(verdictStamp), need = parts(requiredStamp);
    if (need.empty()) return false;
    for (const auto& n : need)
        if (!have.count(n)) return false;
    return true;
}

Result<Json> credit(const fs::path& ws, const Verdict& v, const std::string& requiredStamp) {
    std::error_code ec;
    auto prop = readJson(ws / "proposal.json");
    if (!prop.ok()) return Error{"experiment.no_credit", "no proposal in this workspace"};
    const Json& pj = prop.value();
    if (v.verdict != "strict_pass") return Error{"experiment.no_credit", "verdict " + v.verdict + " earns no credit"};
    if (v.title != pj["title"].asString()) return Error{"experiment.no_credit", "verdict for another title"};
    // A step revoked in the title memory is never credited. Music's revocations live only in ledger/revoked.tsv (its
    // store step.json keeps valid=true); `memory import-steps` reads that file into the journal, so the journal is the
    // record checked here. An unreadable memory refuses rather than credits.
    if (auto run = readJson(ws / "run.json"); run.ok() && !run.value()["memory_root"].asString().empty()) {
        memory::Store store(pathFromUtf8(run.value()["memory_root"].asString()));
        auto st = store.load();
        if (!st.ok()) return Error{"experiment.memory", "the title memory cannot be read: " + st.error().code};
        auto t = st.value().titles.find(v.title);
        if (t != st.value().titles.end())
            for (const auto& s : t->second.steps)
                if (s.revoked && s.digests.source == v.pair.source && s.digests.midi == v.pair.midi)
                    return Error{"experiment.revoked", "the step was revoked: " + s.revokeReason};
    }
    if (!stampCovers(v.rulesStamp, requiredStamp))
        return Error{"experiment.rules_stamp",
                     "the verdict carries rules stamp '" + v.rulesStamp + "', which lacks part of " + requiredStamp};
    if (v.pair.source != pj["pair"]["source_sha256"].asString() || v.pair.midi != pj["pair"]["midi_sha256"].asString())
        return Error{"experiment.no_credit", "the verdict's pair differs from the proposal"};
    Json c = Json::object();
    c["schema"] = "mg.experiment.credit/1";
    c["title"] = v.title;
    c["key"] = v.title + ":" + pj["plan_sha256"].asString() + ":" + pj["step"].asString();
    c["pair"] = pj["pair"];
    c["sound"] = v.sound;
    c["rules_stamp"] = v.rulesStamp;
    // MG-3629 amendment 001 (FR-6, MG-3628 T012): with a catalogue, one credit per title across workspaces. The same
    // key from any workspace is the same credit; another key for a credited title is refused.
    if (auto run = readJson(ws / "run.json"); run.ok() && !run.value()["catalogue_root"].asString().empty()) {
        const fs::path shared = pathFromUtf8(run.value()["catalogue_root"].asString()) / "credits" / (v.title + ".json");
        if (fs::exists(shared, ec)) {
            auto held = readJson(shared);
            if (!held.ok()) return Error{"experiment.credit_held", "the title's catalogue credit cannot be read"};
            if (held.value()["key"].asString() != c["key"].asString())
                return Error{"experiment.credit_held",
                             "title " + v.title + " is already credited: " + held.value()["key"].asString()};
        } else {
            auto w = writeJsonOnce(shared, c);
            if (!w.ok()) return w.error();
            auto again = readJson(shared);  // a concurrent writer may have placed its own record first
            if (!again.ok() || again.value()["key"].asString() != c["key"].asString())
                return Error{"experiment.credit_held", "title " + v.title + " was credited by another workspace"};
        }
    }
    if (fs::exists(ws / "credit.json", ec)) {
        auto have = readJson(ws / "credit.json");
        if (!have.ok()) return have.error();
        if (have.value()["key"].asString() != c["key"].asString())
            return Error{"experiment.no_credit", "a different credit already exists"};
        Json out = have.value();
        out["already"] = true;
        return out;
    }
    auto w = writeJsonOnce(ws / "credit.json", c);
    if (!w.ok()) return w.error();
    c["already"] = false;
    return c;
}

}  // namespace mg::exper
