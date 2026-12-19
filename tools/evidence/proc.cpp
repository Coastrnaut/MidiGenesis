// See proc.h. "process.h" resolves to tools/ledger/process.h (mg_ledger_lib's public include directory); this folder
// has no file of that name on purpose.
#include "proc.h"

#include "canonjson.h"
#include "files.h"
#include "midigenesis/core/platform.h"
#include "process.h"

#include <algorithm>
#include <atomic>
#include <chrono>

namespace mgevidence {

ProcResult runGit(const std::filesystem::path& root, const std::vector<std::string>& args,
                  const std::optional<std::string>& stdinText) {
    const auto r = mgledger::runGit(root, args, stdinText);
    return {r.rc, r.out, {}};
}

ProcResult runProgram(const std::string& program, const std::vector<std::string>& args,
                      const std::filesystem::path& cwd, const std::optional<std::string>& stdinText) {
    const auto r = mgledger::runProgram(program, args, cwd, stdinText);
    return {r.rc, r.out, r.err};
}

namespace {
std::filesystem::path& programPathStore() {
    static std::filesystem::path p;
    return p;
}
}  // namespace

void setProgramPath(const std::string& argv0) {
    std::error_code ec;
    const std::filesystem::path p = pathFromUtf8(argv0);
    programPathStore() = p.has_parent_path() ? std::filesystem::absolute(p, ec).lexically_normal() : std::filesystem::path();
}

std::filesystem::path programDir() { return programPathStore().parent_path(); }

namespace {
std::optional<std::string>& operatorPycStore() {
    static std::optional<std::string> v;
    return v;
}
}  // namespace
void setOperatorPycEnv(std::optional<std::string> value) { operatorPycStore() = std::move(value); }
const std::optional<std::string>& operatorPycEnv() { return operatorPycStore(); }

// ---- MG-950/951/953: a child with a timeout, through mg_evidence_poll exec ------------------------------------------
namespace {

std::atomic<unsigned> g_timedSerial{0};

}  // namespace

std::string onPath(const std::string& program) {
    if (pathFromUtf8(program).has_parent_path()) return program;
    const auto path = mg::platform::getEnv("PATH");
    if (!path) return program;
    const char sep = mg::platform::kWindows ? ';' : ':';
    std::size_t start = 0;
    while (start <= path->size()) {
        const std::size_t end = std::min(path->find(sep, start), path->size());
        const std::string dir = path->substr(start, end - start);
        start = end + 1;
        if (dir.empty()) continue;
        for (const char* ext : {"", ".exe"}) {
            if (*ext && !mg::platform::kWindows) continue;
            std::error_code ec;
            const std::filesystem::path c = pathFromUtf8(dir) / pathFromUtf8(program + ext);
            if (std::filesystem::is_regular_file(c, ec)) return pathToUtf8(c);
        }
    }
    return program;
}

TimedResult runTimed(const std::vector<std::string>& argv, const std::filesystem::path& cwd, double timeoutS) {
    namespace fs = std::filesystem;
    TimedResult r;
    std::error_code ec;
    const fs::path tmp = fs::temp_directory_path(ec) /
                         ("mg-evidence-child-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                          "-" + std::to_string(g_timedSerial++));
    fs::create_directories(tmp, ec);
    mg::Json args = mg::Json::array();
    for (std::size_t i = 0; i < argv.size(); ++i) args.push(mg::Json(i == 0 ? onPath(argv[0]) : argv[i]));
    mg::Json spec = mg::Json::object();
    spec["argv"] = args;
    spec["cwd"] = mg::Json(pathToUtf8(cwd));
    spec["stdout"] = mg::Json(pathToUtf8(tmp / "stdout.bin"));
    spec["stderr"] = mg::Json(pathToUtf8(tmp / "stderr.bin"));
    spec["timeout"] = mg::Json(timeoutS);
    const fs::path poller = programDir() / pathFromUtf8(mg::platform::kWindows ? "mg_evidence_poll.exe" : "mg_evidence_poll");
    if (!writeBytes(tmp / "launch.json", dumps(spec, Form::Pretty))) {
        r.startError = "cannot write the launch spec";
    } else {
        // MG-3720: the poller starts in its own temp folder; the child's folder travels in the spec, so a folder holding
        // '%' (which the launcher's quoting refuses) still reaches the child.
        const ProcResult p = runProgram(pathToUtf8(poller), {"exec", "--spec", pathToUtf8(tmp / "launch.json")}, tmp);
        const auto report = p.rc == 0 ? parseJson(p.out) : std::nullopt;
        if (!report || !report->isObject()) {
            r.startError = p.rc == -1 ? std::string("mg_evidence_poll could not be started")
                                      : "mg_evidence_poll exit " + std::to_string(p.rc) + ": " + p.err;
        } else {
            r.started = true;
            if ((*report)["exit_code"].isNumber()) r.exit = static_cast<int>((*report)["exit_code"].asInt());
            r.out = readBytes(tmp / "stdout.bin").value_or("");
            r.err = readBytes(tmp / "stderr.bin").value_or("");
        }
    }
    fs::remove_all(tmp, ec);
    return r;
}

}  // namespace mgevidence
