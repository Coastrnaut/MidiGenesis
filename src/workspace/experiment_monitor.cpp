// MG-3635 (F26): Qt-free read model of the experiment monitor. See include/midigenesis/workspace/experiment_monitor.h.
#include "midigenesis/workspace/experiment_monitor.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/revision_store.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/midi/smf.h"

namespace fs = std::filesystem;

namespace mg::monitor {
namespace {

constexpr std::uintmax_t kMaxRecordBytes = 64ull << 20;
constexpr std::uintmax_t kMaxChartBytes = 262144;

std::optional<std::string> readBounded(const fs::path& p, std::uintmax_t cap) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    const auto size = fs::file_size(p, ec);
    if (ec || size > cap) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::optional<Json> loadJson(const fs::path& p, std::uintmax_t cap = kMaxRecordBytes) {
    auto text = readBounded(p, cap);
    if (!text) return std::nullopt;
    auto j = Json::parse(*text);
    if (!j || !j.value().isObject()) return std::nullopt;
    return std::move(j).take();
}

Status writeJsonAtomic(const fs::path& p, const Json& value) {
    const std::string text = value.dump() + "\n";
    return midi::writeFileAtomic(p.string(), std::vector<std::uint8_t>(text.begin(), text.end()));
}

std::int64_t epochSeconds(const fs::path& p) {
    std::error_code ec;
    const auto t = fs::last_write_time(p, ec);
    if (ec) return 0;
    // Portable conversion (no clock_cast): shift by the offset between the two clocks now.
    const auto sys = std::chrono::system_clock::now() +
                     std::chrono::duration_cast<std::chrono::system_clock::duration>(t - fs::file_time_type::clock::now());
    return std::chrono::duration_cast<std::chrono::seconds>(sys.time_since_epoch()).count();
}

std::int64_t nowSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string titleOf(const Json& plan) {
    for (const char* key : {"title", "id"})
        if (plan[key].isString() && !plan[key].asString().empty()) return plan[key].asString();
    if (plan["reference"].isObject() && plan["reference"]["id"].isString()) return plan["reference"]["id"].asString();
    return "-";
}

Json planOf(const fs::path& folder) {
    for (const char* name : {"plan.json", "intent.json"})
        if (auto p = loadJson(folder / name)) return *p;
    return Json::object();
}

std::vector<std::string> protectedLanesOf(const Json& plan) {
    std::vector<std::string> lanes;
    auto collect = [&](const Json& locks) {
        if (!locks.isArray()) return;
        for (std::size_t i = 0; i < locks.size(); ++i) {
            const Json& l = locks.asArray()[i];
            if (l.isString()) lanes.push_back(l.asString());
            else if (l.isObject() && l["lane"].isString()) lanes.push_back(l["lane"].asString());
        }
    };
    collect(plan["locks"]);
    for (const char* holder : {"plan", "protections"})
        if (plan[holder].isObject()) collect(plan[holder]["locks"]);
    std::sort(lanes.begin(), lanes.end());
    lanes.erase(std::unique(lanes.begin(), lanes.end()), lanes.end());
    return lanes;
}

std::optional<double> number(const Json& j) {
    if (j.isNumber()) return j.asDouble();
    return std::nullopt;
}

bool validTitle(const std::string& t) {
    if (t.empty() || t.size() > 64) return false;
    return std::all_of(t.begin(), t.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_';
    });
}

// A path from a record stays inside the root: relative, no "..", no root name.
std::optional<fs::path> inside(const fs::path& root, const std::string& rel) {
    if (rel.empty()) return std::nullopt;
    const fs::path p(rel);
    if (p.is_absolute() || p.has_root_name() || p.has_root_directory()) return std::nullopt;
    for (const auto& part : p)
        if (part == "..") return std::nullopt;
    return root / p;
}

// The run record of a lifecycle controller workspace (MG-3629), when the folder holds one.
std::optional<Json> controllerRun(const fs::path& folder) {
    auto run = loadJson(folder / "run.json");
    if (!run || (*run)["schema"].asString() != "mg.experiment.run/1") return std::nullopt;
    return run;
}

// The identity of a run workspace: experiment.json with a 32-hex run id (review runner, or the stdio adapter's
// controller runs), or, for a lifecycle controller workspace without one (`midigenesis lifecycle run PLAN --workspace
// DIR`), a derived id: the first 32 hex characters of SHA-256 of the folder's name. The run record's own run_id has
// another shape and is absent before the first run, so it cannot name the row.
std::optional<Json> identityOf(const fs::path& folder) {
    if (auto id = loadJson(folder / "experiment.json", 1u << 20)) {
        if (validRunId((*id)["run_id"].asString())) return id;
        return std::nullopt;
    }
    if (!controllerRun(folder)) return std::nullopt;
    return Json(JsonObject{{"run_id", sha256Hex(pathToGenericUtf8(folder.filename())).substr(0, 32)}});
}

RunRow rowOf(const fs::path& folder, const Json& identity, std::int64_t staleSeconds) {
    RunRow r;
    r.runId = identity["run_id"].asString();
    const Json plan = planOf(folder);
    r.title = titleOf(plan);
    r.question = plan["question"].asString();
    const auto result = loadJson(folder / "result.json");
    const Json res = result ? *result : Json::object();
    r.state = runState(res, result.has_value());
    r.stop = res["stop"].asString();
    r.decision = res["decision"].asString();
    r.promoted = res["promoted"].asBool();
    r.updatedSeconds = epochSeconds(result ? folder / "result.json" : folder / "experiment.json");
    // A lifecycle controller run (MG-3629): its run record holds the explicit state and stop and is rewritten at every
    // step boundary; the decision record (result.json) adds the decision once the run ends.
    const auto run = controllerRun(folder);
    if (run) {
        r.state = runState(*run, true);
        r.stop = (*run)["stop"].asString();
        r.updatedSeconds = epochSeconds(folder / "run.json");
    }
    r.stale = r.state == "running" && nowSeconds() - r.updatedSeconds > staleSeconds;
    const Json& rows = res["decisions"].isArray() ? res["decisions"] : res["nodes"];
    if (rows.isArray()) {
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const Json& row = rows.asArray()[i];
            const std::string s = row["state"].asString();
            if (s == "completed") ++r.completed;
            else if (s == "pending") ++r.pending;
            else if (s == "failed" || s == "invalid") ++r.failed;
            else if (s == "skipped" || s == "alias") ++r.skipped;
            else if (row.contains("delta")) ++r.completed;
        }
    }
    return r;
}

std::vector<RevisionNode> storedRevisions(const fs::path& root) {
    std::vector<RevisionNode> out;
    std::error_code ec;
    const fs::path dir = root / "revisions";
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (e.path().extension() != ".json") continue;
        const auto rec = loadJson(e.path(), 1u << 20);
        if (!rec || !(*rec)["id"].isString()) continue;
        RevisionNode n;
        n.id = (*rec)["id"].asString();
        if ((*rec)["schema"].asString() == "mg.revision/1") {  // MG-3635 amendment 001: an MG-3632 store record
            n.parent = (*rec)["parent"].asString();
            n.title = (*rec)["title"].asString();
            n.label = (*rec)["alias"].asString().empty() ? n.id : (*rec)["alias"].asString();
            n.state = (*rec)["status"].asString();
            n.sourceSha = (*rec)["pair"]["source_sha256"].asString();
            n.midiSha = (*rec)["pair"]["midi_sha256"].asString();
            n.verified = n.state == "verified";
            out.push_back(std::move(n));
            continue;
        }
        n.parent = (*rec)["parent"].asString();
        n.title = (*rec)["title"].asString();
        n.label = (*rec)["label"].asString(n.id);
        n.state = (*rec)["state"].asString((*rec)["verified"].asBool() ? "verified" : "unverified");
        n.chart = (*rec)["chart"].asString();
        n.sourceSha = (*rec)["source_sha256"].asString();
        n.midiSha = (*rec)["midi_sha256"].asString();
        n.verified = (*rec)["verified"].asBool();
        out.push_back(std::move(n));
    }
    std::stable_sort(out.begin(), out.end(), [](const RevisionNode& a, const RevisionNode& b) { return a.id < b.id; });
    return out;
}

std::optional<PointerState> loadPointer(const fs::path& root, const std::string& title) {
    if (!validTitle(title)) return std::nullopt;
    const auto rec = loadJson(root / "pointers" / (title + ".json"), 1u << 20);
    if (!rec) return std::nullopt;
    PointerState p;
    p.title = title;
    p.revision = (*rec)["revision"].asString();
    p.generation = (*rec)["generation"].asInt();
    const Json& prior = (*rec)["prior"];
    if (prior.isArray())
        for (std::size_t i = 0; i < prior.size(); ++i) p.prior.push_back(prior.asArray()[i].asString());
    else if (prior.isString() && !prior.asString().empty())
        p.prior.push_back(prior.asString());  // MG-3635 amendment 001: the MG-3632 store's pointer names one prior
    return p;
}

// MG-3635 amendment 001: the title's pointer belongs to an MG-3632 revision store (one prior id, or the store journal).
bool storePointer(const fs::path& root, const std::string& title) {
    std::error_code ec;
    if (fs::exists(root / "journal" / (title + ".jsonl"), ec)) return true;
    const auto rec = loadJson(root / "pointers" / (title + ".json"), 1u << 20);
    return rec && (rec->contains("txn") || (*rec)["prior"].isString());
}

double steadySeconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

Json pointerJson(const PointerState& p) {
    Json prior = Json::array();
    for (const auto& id : p.prior) prior.push(Json(id));
    return Json(JsonObject{{"title", p.title}, {"revision", p.revision}, {"generation", p.generation}, {"prior", prior}});
}

EvidenceLink link(const fs::path& root, const fs::path& file, const std::string& label, const std::string& recorded) {
    EvidenceLink l;
    l.label = label;
    std::error_code ec;
    l.relativePath = fs::relative(file, root, ec).generic_string();
    l.exists = fs::is_regular_file(file, ec);
    l.sha256 = recorded;
    if (l.exists && !recorded.empty()) {
        const auto h = sha256File(file.string());
        l.matches = h && h.value().first == recorded;
    } else if (!l.exists && !recorded.empty()) {
        l.matches = false;
    }
    return l;
}

std::string laneOf(const std::string& line) {
    std::size_t a = line.find_first_not_of(" \t");
    if (a == std::string::npos) return {};
    std::size_t b = line.find_first_of(" \t:|", a);
    return line.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text) {
        if (c == '\n') {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();
            lines.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

}  // namespace

bool validRunId(const std::string& id) {
    return id.size() == 32 && std::all_of(id.begin(), id.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string runState(const Json& result, bool hasResult) {
    static const std::set<std::string> kStates = {"queued", "running", "paused", "completed", "retained", "failed"};
    if (!hasResult) return "queued";
    if (result["state"].isString() && kStates.count(result["state"].asString())) return result["state"].asString();
    const std::string stop = result["stop"].asString();
    if (stop == "queued") return "queued";
    if (stop == "running" || stop == "round complete") return "running";
    if (stop == "cancelled" || stop == "cancellation requested" || stop == "budget" || stop == "pressure or QUIET" ||
        stop == "interrupted during verification")
        return "paused";
    if (stop == "error" || stop == "required comparison failed" || stop == "invalid required control" ||
        stop.rfind("reproof failed", 0) == 0 || result.contains("error"))
        return "failed";
    if (result["promoted"].asBool() || (result["decision"].isString() && result["decision"].asString() != "retain"))
        return "completed";
    return "retained";
}

std::vector<DiffLine> lineDiff(const std::string& before, const std::string& after, const std::vector<std::string>& protectedLanes) {
    const auto a = splitLines(before), b = splitLines(after);
    const std::set<std::string> locked(protectedLanes.begin(), protectedLanes.end());
    auto mark = [&](char op, const std::string& text) { return DiffLine{op, text, op != ' ' && locked.count(laneOf(text)) > 0}; };
    std::size_t pre = 0;
    while (pre < a.size() && pre < b.size() && a[pre] == b[pre]) ++pre;
    std::size_t suf = 0;
    while (suf < a.size() - pre && suf < b.size() - pre && a[a.size() - 1 - suf] == b[b.size() - 1 - suf]) ++suf;
    const std::size_t n = a.size() - pre - suf, m = b.size() - pre - suf;
    std::vector<DiffLine> out;
    for (std::size_t i = 0; i < pre; ++i) out.push_back(mark(' ', a[i]));
    if (n * m > 4'000'000) {  // too large for the table: the middle is one replacement
        for (std::size_t i = 0; i < n; ++i) out.push_back(mark('-', a[pre + i]));
        for (std::size_t j = 0; j < m; ++j) out.push_back(mark('+', b[pre + j]));
    } else {
        std::vector<std::vector<std::uint32_t>> t(n + 1, std::vector<std::uint32_t>(m + 1, 0));
        for (std::size_t i = n; i-- > 0;)
            for (std::size_t j = m; j-- > 0;)
                t[i][j] = a[pre + i] == b[pre + j] ? t[i + 1][j + 1] + 1 : std::max(t[i + 1][j], t[i][j + 1]);
        std::size_t i = 0, j = 0;
        while (i < n && j < m) {
            if (a[pre + i] == b[pre + j]) {
                out.push_back(mark(' ', a[pre + i]));
                ++i, ++j;
            } else if (t[i + 1][j] >= t[i][j + 1]) {
                out.push_back(mark('-', a[pre + i++]));
            } else {
                out.push_back(mark('+', b[pre + j++]));
            }
        }
        while (i < n) out.push_back(mark('-', a[pre + i++]));
        while (j < m) out.push_back(mark('+', b[pre + j++]));
    }
    for (std::size_t k = a.size() - suf; k < a.size(); ++k) out.push_back(mark(' ', a[k]));
    return out;
}

FolderMonitorSource::FolderMonitorSource(fs::path root, std::int64_t staleSeconds) : root_(std::move(root)), staleSeconds_(staleSeconds) {}

Result<std::vector<RunRow>> FolderMonitorSource::listRuns() {
    std::error_code ec;
    if (!fs::is_directory(root_, ec)) return Result<std::vector<RunRow>>::fail("monitor.root.unavailable", "the experiment folder is not reachable");
    std::vector<RunRow> rows;
    for (const auto& e : fs::directory_iterator(root_, ec)) {
        if (!e.is_directory(ec)) continue;
        const auto identity = identityOf(e.path());
        if (!identity) continue;
        rows.push_back(rowOf(e.path(), *identity, staleSeconds_));
    }
    if (ec) return Result<std::vector<RunRow>>::fail("monitor.root.unavailable", "the experiment folder could not be listed");
    std::sort(rows.begin(), rows.end(), [](const RunRow& x, const RunRow& y) {
        return x.title != y.title ? x.title < y.title : x.runId < y.runId;
    });
    return rows;
}

Result<fs::path> FolderMonitorSource::runFolder(const std::string& runId) const {
    if (!validRunId(runId)) return Result<fs::path>::fail("monitor.run.id", "a run id is 32 lowercase hex characters");
    std::error_code ec;
    if (!fs::is_directory(root_, ec)) return Result<fs::path>::fail("monitor.root.unavailable", "the experiment folder is not reachable");
    const fs::path direct = root_ / ("experiment-" + runId);
    if (auto id = identityOf(direct); id && (*id)["run_id"].asString() == runId) return direct;
    for (const auto& e : fs::directory_iterator(root_, ec)) {
        if (!e.is_directory(ec)) continue;
        if (auto id = identityOf(e.path()); id && (*id)["run_id"].asString() == runId) return e.path();
    }
    return Result<fs::path>::fail("monitor.run.unknown", "no run with this id under the experiment folder");
}

Result<RunDetail> FolderMonitorSource::detail(const std::string& runId) {
    auto folder = runFolder(runId);
    if (!folder) return folder.error();
    const auto identity = identityOf(folder.value());
    if (!identity) return Result<RunDetail>::fail("monitor.run.unreadable", "experiment.json or run.json is missing or not JSON");
    RunDetail d;
    d.row = rowOf(folder.value(), *identity, staleSeconds_);
    const Json plan = planOf(folder.value());
    d.protectedLanes = protectedLanesOf(plan);
    const auto result = loadJson(folder.value() / "result.json");
    const Json res = result ? *result : Json::object();
    // Review runner: decisions[]; lifecycle controller: the decision record's nodes[] (same id, state, reason, control).
    const Json& rows = res["decisions"].isArray() ? res["decisions"] : res["nodes"];
    for (std::size_t i = 0; rows.isArray() && i < rows.size(); ++i) {
        const Json& r = rows.asArray()[i];
        ChoiceRow c;
        c.id = r["id"].asString();
        c.state = r["state"].asString(r.contains("delta") ? "completed" : "");
        c.reason = r["reason"].asString();
        c.alias = r["alias"].asString();
        c.control = r["control"].asBool();
        c.eligible = r["eligible"].asBool();
        c.useful = r["useful"].asBool();
        c.chartDelta = number(r["delta"]["chart"]);
        c.midiDelta = number(r["delta"]["midi"]);
        c.chartFromOriginal = number(r["delta_from_original"]["chart"]);
        c.midiFromOriginal = number(r["delta_from_original"]["midi"]);
        if (r["terms"].isObject())
            for (const auto& [name, v] : r["terms"].asObject())
                if (v.isNumber()) c.terms.emplace_back(name, v.asDouble());
        d.choices.push_back(std::move(c));
    }
    // Revision tree: stored records of this title, then the run's choices as candidate children of its parent.
    d.pointer = loadPointer(root_, d.row.title);
    for (auto& n : storedRevisions(root_)) {
        if (d.row.title != "-" && !n.title.empty() && n.title != d.row.title) continue;
        n.current = d.pointer && d.pointer->revision == n.id;
        d.revisions.push_back(std::move(n));
    }
    const std::string parent = plan["parent"].isString() ? plan["parent"].asString() : (d.pointer ? d.pointer->revision : std::string("reference"));
    for (const auto& c : d.choices) {
        if (!c.alias.empty() || c.control) continue;
        RevisionNode n;
        n.id = "candidate:" + d.row.runId.substr(0, 8) + ":" + c.id;
        n.parent = parent;
        n.title = d.row.title;
        n.label = c.id;
        n.state = c.state;
        n.candidate = true;
        d.revisions.push_back(std::move(n));
    }
    // Evidence: the run's own records, each choice's proof manifest and each stored revision's chart.
    for (const char* name : {"experiment.json", "plan.json", "intent.json", "build.json", "run.json", "result.json"})
        if (fs::exists(folder.value() / name)) d.evidence.push_back(link(root_, folder.value() / name, name, ""));
    std::error_code ec;
    std::vector<fs::path> checkpoints;
    for (const auto& e : fs::directory_iterator(folder.value(), ec))
        if (e.path().filename().string().rfind("checkpoint-", 0) == 0) checkpoints.push_back(e.path());
    std::sort(checkpoints.begin(), checkpoints.end());
    for (const auto& p : checkpoints) d.evidence.push_back(link(root_, p, p.filename().string(), ""));
    for (std::size_t i = 0; rows.isArray() && i < rows.size(); ++i) {
        const Json& r = rows.asArray()[i];
        if (!r["proof"].isString()) continue;
        if (auto proof = inside(folder.value() / "work", r["proof"].asString()))
            d.evidence.push_back(link(root_, *proof / "manifest.json", r["id"].asString() + " proof", r["manifest"].asString()));
    }
    for (const auto& n : d.revisions)
        if (auto chart = inside(root_, n.chart)) d.evidence.push_back(link(root_, *chart, n.label + " chart", n.sourceSha));
    return d;
}

Result<std::vector<DiffLine>> FolderMonitorSource::diff(const std::string& runId, const std::string& fromRevision, const std::string& toRevision) {
    auto d = detail(runId);
    if (!d) return d.error();
    auto chartOf = [&](const std::string& id) -> std::optional<std::string> {
        for (const auto& n : d.value().revisions)
            if (n.id == id)
                if (auto p = inside(root_, n.chart)) return readBounded(*p, kMaxChartBytes);
        return std::nullopt;
    };
    const auto before = chartOf(fromRevision), after = chartOf(toRevision);
    if (!before || !after) return Result<std::vector<DiffLine>>::fail("monitor.diff.unavailable", "a revision has no readable chart under the experiment folder");
    return lineDiff(*before, *after, d.value().protectedLanes);
}

Status FolderMonitorSource::requestCancel(const std::string& runId) {
    auto folder = runFolder(runId);
    if (!folder) return folder.error();
    return cancelRun(folder.value());
}

// A workspace of the C++ lifecycle controller (MG-3629: run.json) is answered by the controller itself; a workspace of
// the review experiment runner (experiment.json, result.json) by the records below.
Result<Json> runStatus(const fs::path& workspace) {
    if (fs::exists(workspace / "run.json")) return exper::status(workspace);
    const auto identity = loadJson(workspace / "experiment.json", 1u << 20);
    if (!identity || !validRunId((*identity)["run_id"].asString()))
        return Result<Json>::fail("monitor.run.unknown", "no experiment workspace here (experiment.json with a run id)");
    if (fs::exists(workspace / "result.json")) {
        auto result = loadJson(workspace / "result.json");
        if (!result) return Result<Json>::fail("monitor.run.unreadable", "result.json is not readable JSON");
        return *result;
    }
    return Json(JsonObject{{"run_id", (*identity)["run_id"].asString()}, {"stop", "queued"}});
}

Status cancelRun(const fs::path& workspace) {
    if (fs::exists(workspace / "run.json")) {
        auto run = exper::status(workspace);
        if (!run) return run.error();
        const std::string state = run.value()["state"].asString();
        if (state != "queued" && state != "running")
            return Status::fail("monitor.cancel.not_running", "only a queued or running run can be cancelled (state " + state + ")");
        return exper::cancel(workspace);
    }
    const auto identity = loadJson(workspace / "experiment.json", 1u << 20);
    if (!identity || !validRunId((*identity)["run_id"].asString()))
        return Status::fail("monitor.run.unknown", "no experiment workspace here (experiment.json with a run id)");
    const auto result = loadJson(workspace / "result.json");
    const std::string state = runState(result ? *result : Json::object(), result.has_value());
    if (state != "queued" && state != "running")
        return Status::fail("monitor.cancel.not_running", "only a queued or running run can be cancelled (state " + state + ")");
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    return writeJsonAtomic(workspace / "cancel", Json(JsonObject{{"at", static_cast<std::int64_t>(ns)}}));
}

Result<PointerState> FolderMonitorSource::rollback(const std::string& title, std::int64_t expectedGeneration) {
    using R = Result<PointerState>;
    if (!validTitle(title)) return R::fail("monitor.rollback.title", "a title is 1-64 letters, digits, '-' or '_'");
    // MG-4916: two windows take turns from the first look at the selection to its change, so only one of them goes back. The lease
    // of a revision store doesn't do that: every window takes it under the same name.
    platform::NamedProcessLock turn(recordLockName(root_ / "pointers" / (title + ".json")));
    const auto until = std::chrono::steady_clock::now() + kWindowRecordWait;  // ruling 368: for the turn and the journal together
    if (!waitForLock(turn, kWindowRecordWait))
        return R::fail("monitor.rollback.busy", turn.createFailed() ? "the selection could not be locked on this computer; nothing changed"
                                                                    : "another program is using this selection; nothing changed, so try again");
    if (storePointer(root_, title)) return storeRollback(title, expectedGeneration, until);
    auto current = loadPointer(root_, title);
    if (!current) return R::fail("monitor.rollback.no_pointer", "this title has no private selection pointer");
    if (current->generation != expectedGeneration)
        return R::fail("monitor.rollback.stale", "the selection changed since it was read (generation " + std::to_string(current->generation) +
                                                     ", expected " + std::to_string(expectedGeneration) + "); refresh and review again");
    if (current->prior.empty()) return R::fail("monitor.rollback.no_prior", "there is no earlier selection to restore");
    const std::string target = current->prior.back();
    bool verified = false;
    for (const auto& n : storedRevisions(root_)) verified = verified || (n.id == target && n.verified);
    if (!verified) return R::fail("monitor.rollback.unverified", "the earlier selection " + target + " has no verified revision record");
    PointerState next = *current;
    next.revision = target;
    next.prior.pop_back();
    next.generation = current->generation + 1;
    // Journal the prior and proposed pointer first, then swap the pointer file atomically, then read it back.
    const fs::path journal = root_ / "pointers" / (title + ".journal");
    const std::string entry = Json(JsonObject{{"op", "rollback"}, {"prior", pointerJson(*current)}, {"proposed", pointerJson(next)}}).dump();
    RecordAppendOptions wait;
    wait.lockWait = std::max(std::chrono::milliseconds(0), std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now()));
    if (!appendRecordLine(journal, entry, wait).ok())
        return R::fail("monitor.rollback.journal", "the pointer journal could not be written; nothing changed");
    if (auto st = writeJsonAtomic(root_ / "pointers" / (title + ".json"), pointerJson(next)); !st) return st.error();
    auto back = loadPointer(root_, title);
    if (!back || back->revision != next.revision || back->generation != next.generation)
        return R::fail("monitor.rollback.readback", "the pointer read back differs from the one written");
    return *back;
}

// MG-3635 amendment 001 (T018): the rollback through the MG-3632 revision store. The panel takes the title lease as
// `studio-monitor`, the store checks the generation, journals and swaps its pointer, and the lease is released again.
Result<PointerState> FolderMonitorSource::storeRollback(const std::string& title, std::int64_t expectedGeneration,
                                                        std::chrono::steady_clock::time_point until) {
    using R = Result<PointerState>;
    static const char* kHolder = "studio-monitor";
    rev::StoreOptions options;
    options.journalUntil = until;
    options.crashAt = storeBoundary_;
    rev::RevisionStore store(root_, options);
    auto cur = store.pointer(title);
    if (!cur.ok() || !cur.value()) return R::fail("monitor.rollback.no_pointer", "this title has no readable store pointer");
    if (cur.value()->generation != expectedGeneration)
        return R::fail("monitor.rollback.stale", "the selection changed since it was read (generation " + std::to_string(cur.value()->generation) +
                                                     ", expected " + std::to_string(expectedGeneration) + "); refresh and review again");
    if (cur.value()->prior.empty()) return R::fail("monitor.rollback.no_prior", "there is no earlier selection to restore");
    auto lease = exper::takeLease(root_, title, kHolder, steadySeconds(), 3600);
    if (!lease.ok())
        return R::fail("monitor.rollback.lease", "another writer holds the title lease (" + lease.error().message + "); nothing changed");
    auto done = store.rollback(title, expectedGeneration, kHolder);
    (void)exper::releaseLease(root_, title, kHolder);
    if (!done.ok()) {
        const std::string& c = done.error().code;
        const std::string code = c == "revision.stale_generation"                          ? "monitor.rollback.stale"
                                 : c == "revision.no_prior"                                ? "monitor.rollback.no_prior"
                                 : c == "revision.missing" || c == "revision.evidence_changed" || c == "revision.digest" ? "monitor.rollback.unverified"
                                 : c == "revision.lease"                                   ? "monitor.rollback.lease"
                                                                                           : "monitor.rollback.store";
        // MG-4916: "nothing changed" only when the selection on disk is still the one that the person saw.
        const auto now = store.pointer(title);
        const std::string end = !now.ok() || !now.value() ? "; the selection can't be read now, so look at it before you try again"
                                : now.value()->generation == expectedGeneration && now.value()->revision == cur.value()->revision
                                    ? "; nothing changed"
                                    : "; the selection is now " + now.value()->revision + ", so don't go back again for this step";
        return R::fail(code, done.error().message + " (" + c + ")" + end);
    }
    auto back = loadPointer(root_, title);
    if (!back) return R::fail("monitor.rollback.readback", "the store pointer could not be read back");
    if (done.value()["journal_incomplete"].asBool(false))
        back->note = "The selection went back to " + back->revision + ", but its journal could not be completed. Don't go back again for this step.";
    return *back;
}

}  // namespace mg::monitor
