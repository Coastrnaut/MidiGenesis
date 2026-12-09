// Starting git and other programs for mg_evidence (MG-906). Every start goes through the repository tooling's one
// allowlisted launch site, mg_ledger's process helper (tools/ledger/process.cpp: popen with checked quoting; an
// argument holding '%' or '"' on Windows, or a line break, is refused with rc -1). No shell syntax is built here.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

struct ProcResult {
    int rc = -1;       // exit code; -1 when the program could not be started or an argument cannot be passed safely
    std::string out;   // stdout bytes
    std::string err;   // stderr bytes (empty for git)
};

// git -C <root> <args...>; stdout captured (binary), stderr discarded; stdin text optional (cat-file --batch).
ProcResult runGit(const std::filesystem::path& root, const std::vector<std::string>& args,
                  const std::optional<std::string>& stdinText = std::nullopt);
// <program> <args...> in <cwd>; stdout and stderr captured.
ProcResult runProgram(const std::string& program, const std::vector<std::string>& args,
                      const std::filesystem::path& cwd, const std::optional<std::string>& stdinText = std::nullopt);

// A child with a timeout (MG-950/951/953): started through mg_evidence_poll exec (beside this program), stdout and
// stderr captured. `exit` is empty when the timeout ended the child or it did not start (`started` false, startError).
struct TimedResult {
    bool started = false;
    std::optional<int> exit;
    std::string out, err, startError;
};
TimedResult runTimed(const std::vector<std::string>& argv, const std::filesystem::path& cwd, double timeoutS);
// A bare program name looked up on PATH as subprocess does (the poller's POSIX start does not search PATH).
std::string onPath(const std::string& program);

// The folder of the running mg_evidence (from argv[0], set by main); empty when argv[0] named no folder.
void setProgramPath(const std::string& argv0);
std::filesystem::path programDir();
// MG-769 amendment 001 (freeze-env): PYTHONDONTWRITEBYTECODE as the operator's shell had it, captured by main before it
// sets "1" for every child; nullopt when it was unset.
void setOperatorPycEnv(std::optional<std::string> value);
const std::optional<std::string>& operatorPycEnv();

}  // namespace mgevidence
