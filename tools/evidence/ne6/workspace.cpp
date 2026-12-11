// MG-1150: one fresh, empty workspace per cell (research D6). Path confinement plus closing, not an OS sandbox: the
// next cell's only file root is its own new workspace and the prior cell's workspace no longer exists at its old path.
#include "ne6.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <ctime>
#include <fstream>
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
    const fs::path cache = ws / ".cache";
    fs::create_directories(cache, ec);
    r.status = "running";
    mg::platform::BoundedOptions opt;
    opt.cwd = ws;
    opt.timeoutSeconds = spec.timeoutSeconds;
    opt.env = {{"MG_CACHE_DIR", cache.string()}, {"XDG_CACHE_HOME", cache.string()}};
    std::vector<std::string> args = spec.args;
    args.insert(args.end(), {"--cell-id", spec.cellId, "--arm", spec.arm});
    const auto res = mg::platform::runBounded(spec.program, args, opt);
    std::istringstream lines(res.out);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line);
        std::string tag, a, b;
        ls >> tag >> a >> b;
        if (tag == "read" && !a.empty() && b.size() == 64) r.reads.push_back(Read{a, b});
        if (tag == "spy_sends") r.spySends = std::atoi(a.c_str());
    }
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
    r.endedUtc = utcNow();
    appendCellLine(spec, r);
    return r;
}

}  // namespace mgevidence::ne6
