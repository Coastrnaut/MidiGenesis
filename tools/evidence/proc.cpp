// See proc.h. "process.h" resolves to tools/ledger/process.h (mg_ledger_lib's public include directory); this folder
// has no file of that name on purpose.
#include "proc.h"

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

}  // namespace mgevidence
