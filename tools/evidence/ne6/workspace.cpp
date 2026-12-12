// MG-1150: one fresh, empty workspace per cell (research D6). Path confinement plus closing, not an OS sandbox: the
// next cell's only file root is its own new workspace and the prior cell's workspace no longer exists at its old path.
#include "ne6.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace mgevidence::ne6 {

std::string utcNow() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

std::string listingSha256(const fs::path& dir) {
    std::vector<std::string> names;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        names.push_back(fs::relative(it->path(), dir).generic_string() + (it->is_directory() ? "/" : ""));
    std::sort(names.begin(), names.end());
    std::string text;
    for (const auto& n : names) text += n + "\n";
    return mg::sha256Hex(text);
}

namespace {

void appendCellLine(const CellSpec& spec, const CellResult& r) {
    mg::Json line = mg::Json::object();
    line["schema"] = "mg.ne6_cell/1";
    line["cell_id"] = spec.cellId;
    line["block_id"] = spec.blockId;
    line["pair_no"] = static_cast<std::int64_t>(spec.pairNo);
    line["arm"] = spec.arm;
    line["workspace"] = r.workspace;
    line["empty_listing_sha256"] = r.emptyListingSha256;
    mg::Json reads = mg::Json::array();
    for (const auto& rd : r.reads) {
        mg::Json o = mg::Json::object();
        o["path"] = rd.path;
        o["sha256"] = rd.sha256;
        reads.push(o);
    }
    line["reads"] = reads;
    line["adapter"] = "mock";
    line["spy_sends"] = static_cast<std::int64_t>(r.spySends);
    if (r.childPid > 0) {
        line["child_pid"] = static_cast<std::int64_t>(r.childPid);
        line["child_start_time"] = r.childStartTime;
    }
    line["status"] = r.status;
    if (!r.code.empty()) line["code"] = r.code;
    if (!r.closedTo.empty()) line["closed_to"] = r.closedTo;
    line["started_utc"] = r.startedUtc;
    line["ended_utc"] = r.endedUtc;
    std::ofstream out(spec.record / "cells.jsonl", std::ios::binary | std::ios::app);
    out << line.dump() << "\n";
    if (!out) throw std::runtime_error("cannot append to " + (spec.record / "cells.jsonl").generic_string());
}

void makeReadOnly(const fs::path& dir) {
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file())
            fs::permissions(it->path(), fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                            fs::perm_options::remove, ec);
}

// The route's transport spy (MG-1078, kept by MG-1127's mock route): real_validation stamps `transport_spy` with its six
// counts into the `result.json` of its output folder, here the cell's workspace. The count read is
// `transport_attempts`, the calls of the one guarded HTTP transport; a scripted mock adapter never adds to it. Nothing
// is returned when the record or one of its counts is missing, so a cell without a spy is never logged as 0 sends.
std::optional<int> transportSpySends(const fs::path& resultFile) {
    std::ifstream in(resultFile, std::ios::binary);
    if (!in) return std::nullopt;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto doc = mg::Json::parseStrict(text);
    if (!doc.ok() || !doc.value().isObject() || !doc.value()["transport_spy"].isObject()) return std::nullopt;
    const mg::Json& spy = doc.value()["transport_spy"];
    for (const char* count : {"chain_builds", "adapter_sends", "wire_sends", "transport_attempts", "host_lookups", "network_objects"})
        if (!spy[count].isInt() || spy[count].asInt() < 0) return std::nullopt;
    return static_cast<int>(spy["transport_attempts"].asInt());
}

}  // namespace

CellResult runCell(const CellSpec& spec) {
    CellResult r;
    r.startedUtc = utcNow();
    const fs::path ws = spec.record / "cells" / spec.cellId / "ws";
    r.workspace = ws.generic_string();
    std::error_code ec;
    fs::create_directories(spec.record, ec);
    auto refuse = [&](const std::string& code, const std::string& msg) {
        r.status = "refused";
        r.code = code;
        r.endedUtc = utcNow();
        appendCellLine(spec, r);
        throw Refusal(code, msg);
    };
    if (fs::exists(ws, ec)) {
        if (!fs::is_empty(ws, ec) || ec) refuse("ne6.workspace_not_empty", "workspace not empty: " + r.workspace);
        refuse("ne6.workspace_not_empty", "workspace already exists: " + r.workspace);
    }
    ec.clear();
    if (!fs::create_directories(ws, ec) || ec) refuse("ne6.workspace_create_failed", "cannot create " + r.workspace);
    r.emptyListingSha256 = listingSha256(ws);
    for (const auto& in : spec.inputs) {
        const fs::path dst = ws / in.filename();
        fs::copy_file(in, dst, fs::copy_options::none, ec);
        if (ec) refuse("ne6.workspace_create_failed", "cannot stage " + in.generic_string());
        r.reads.push_back(Read{in.filename().generic_string(), fileSha256(dst)});
    }
    const fs::path routeResult = ws / "result.json";  // written by the cell child only, never staged
    if (fs::exists(routeResult, ec)) refuse("ne6.workspace_create_failed", "an input may not be named result.json");
    const fs::path cache = ws / ".cache";
    fs::create_directories(cache, ec);
    r.status = "running";
    mg::platform::BoundedOptions opt;
    opt.cwd = ws;
    opt.timeoutSeconds = spec.timeoutSeconds;
    opt.env = {{"MG_CACHE_DIR", cache.string()}, {"XDG_CACHE_HOME", cache.string()}};
    if (!spec.journalPath.empty()) opt.env.push_back({"MG_NE6_JOURNAL", spec.journalPath});
    if (!spec.blockReservation.empty()) opt.env.push_back({"MG_NE6_BLOCK_RESERVATION", spec.blockReservation});
    if (!spec.killAt.empty()) opt.env.push_back({"MG_NE6_KILL_AT", spec.killAt});
    std::vector<std::string> args = spec.args;
    args.insert(args.end(), {"--cell-id", spec.cellId, "--arm", spec.arm});
    // MG-1151: the child is recorded (PID file first, then the cell log and the operator log) before it runs its own
    // code on Windows, right after it starts on POSIX (BoundedOptions::onStarted).
    opt.onStarted = [&](long long pid, const std::string& start) {
        recordChild(spec.record, pid, start, spec.cellId);
        r.childPid = pid;
        r.childStartTime = start;
        OperatorSink(spec.record).write(OperatorRecord{spec.blockId, 0, 0, 0, "",
                                                       "child_started pid=" + std::to_string(pid) + " start=" + start +
                                                           " cell=" + spec.cellId});
    };
    const auto res = mg::platform::runBounded(spec.program, args, opt);
    std::istringstream lines(res.out);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line);
        std::string tag, a, b;
        ls >> tag >> a >> b;
        if (tag == "read" && !a.empty() && b.size() == 64) r.reads.push_back(Read{a, b});
    }
    const std::optional<int> spy = transportSpySends(routeResult);
    r.spySends = spy.value_or(-1);
    // Close: move under <record>/closed/<cell_id>/ and make it read-only before the next cell starts.
    const fs::path closed = spec.record / "closed" / spec.cellId;
    fs::create_directories(closed.parent_path(), ec);
    fs::rename(ws, closed, ec);
    if (ec) throw std::runtime_error("cannot close workspace " + r.workspace + ": " + ec.message());
    makeReadOnly(closed);
    r.closedTo = closed.generic_string();
    r.status = "closed";
    if (res.kind != mg::platform::RunKind::Exited || !res.exitCode || *res.exitCode != 0) {
        r.code = std::string("ne6.cell_child_") + mg::platform::runKindName(res.kind);
        if (res.kind == mg::platform::RunKind::Exited) r.code = "ne6.cell_child_failed";
    }
    if (!spy && r.code.empty()) r.code = "ne6.cell_spy_missing";
    r.endedUtc = utcNow();
    appendCellLine(spec, r);
    return r;
}

// ---- MG-1151: own-PID records, the operator sink and `ne6 stop` ----

void recordChild(const fs::path& record, long long pid, const std::string& startTime, const std::string& cellId) {
    std::error_code ec;
    fs::create_directories(record / "operator", ec);
    mg::Json line = mg::Json::object();
    line["pid"] = static_cast<std::int64_t>(pid);
    line["start_time"] = startTime;
    line["cell_id"] = cellId;
    line["role"] = "cell_child";
    line["started_utc"] = utcNow();
    std::ofstream out(record / "operator" / "pids.jsonl", std::ios::binary | std::ios::app);
    out << line.dump() << "\n";
    out.flush();
    if (!out) throw std::runtime_error("cannot append to operator/pids.jsonl");
}

bool operatorMessageAllowed(const std::string& m) {
    for (const char* prefix : {"child_started pid=", "stopped pid=", "not_alive pid=", "PID reused pid=",
                               "stop failed pid=", "ne6.halt.unknown_children", "run started", "run ended",
                               "block started", "block ended", "block refused", "lock_holder_dead pid=",
                               "journal_replayed entries=", "cell="})
        if (m.rfind(prefix, 0) == 0) return true;
    return false;
}

OperatorSink::OperatorSink(fs::path record, std::string* console) : dir_(std::move(record) / "operator"), console_(console) {}

void OperatorSink::write(const OperatorRecord& r) {
    if (!operatorMessageAllowed(r.message)) throw std::logic_error("operator message outside the closed list");
    std::error_code ec;
    fs::create_directories(dir_, ec);
    const std::string time = utcNow();
    std::ostringstream text;
    text << "time_utc=" << time << " block=" << r.block << " cells_done=" << r.cellsDone << " cells_total="
         << r.cellsTotal << " pooled_cost_micro_usd=" << r.pooledCostMicroUsd << " stop_class=" << r.stopClass
         << " message=" << r.message << "\n";
    {
        std::ofstream out(dir_ / "operator.log", std::ios::binary | std::ios::app);
        out << text.str();
    }
    mg::Json doc = mg::Json::object();
    doc["time_utc"] = time;
    doc["block"] = r.block;
    doc["cells_done"] = r.cellsDone;
    doc["cells_total"] = r.cellsTotal;
    doc["pooled_cost_micro_usd"] = r.pooledCostMicroUsd;
    doc["stop_class"] = r.stopClass;
    doc["message"] = r.message;
    {
        std::ofstream out(dir_ / "status.json", std::ios::binary | std::ios::trunc);
        out << doc.dump(2) << "\n";
    }
    if (console_) *console_ += r.message + "\n";
}

std::vector<std::string> stopRecordedChildren(const fs::path& record, std::string* console) {
    const fs::path file = record / "operator" / "pids.jsonl";
    std::ifstream in(file, std::ios::binary);
    if (!in) throw Refusal("ne6.halt.unknown_children", "no PID file " + file.generic_string() + "; nothing stopped");
    struct Child {
        long long pid;
        std::string start;
    };
    std::vector<Child> children;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto doc = mg::Json::parseStrict(line);
        if (!doc.ok() || !doc.value().isObject() || !doc.value()["pid"].isInt() || doc.value()["pid"].asInt() <= 0 ||
            !doc.value()["start_time"].isString())
            throw Refusal("ne6.halt.unknown_children", "unparsable PID file line; nothing stopped");
        children.push_back(Child{doc.value()["pid"].asInt(), doc.value()["start_time"].asString()});
    }
    std::vector<std::string> lines;
    OperatorSink sink(record, console);
    for (const auto& c : children) {
        const auto outcome = mg::platform::stopRecordedProcess(c.pid, c.start);
        std::string msg;
        switch (outcome) {
            case mg::platform::StopOutcome::stopped: msg = "stopped pid="; break;
            case mg::platform::StopOutcome::not_alive: msg = "not_alive pid="; break;
            case mg::platform::StopOutcome::pid_reused: msg = "PID reused pid="; break;
            case mg::platform::StopOutcome::failed: msg = "stop failed pid="; break;
        }
        msg += std::to_string(c.pid);
        sink.write(OperatorRecord{"", 0, 0, 0, "", msg});
        lines.push_back(msg);
    }
    return lines;
}

}  // namespace mgevidence::ne6
