// See proc.h. "process.h" resolves to tools/ledger/process.h (mg_ledger_lib's public include directory); this folder
// has no file of that name on purpose.
#include "proc.h"

#include "files.h"
#include "process.h"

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

}  // namespace mgevidence
