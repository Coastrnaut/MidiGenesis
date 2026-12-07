// Starting git and other programs (MG-837, R6-261; MG-987: on the platform seam). See process.h.
#include "process.h"

#include "midigenesis/core/platform.h"

namespace mgledger {

ProcessResult runGit(const std::filesystem::path& root, const std::vector<std::string>& args,
                     const std::optional<std::string>& stdinText) {
    std::vector<std::string> all = {"-C", root.generic_string()};
    all.insert(all.end(), args.begin(), args.end());
    mg::platform::CommandOptions opt;
    opt.stdinText = stdinText;
    opt.captureStderr = false;  // Python captured it and never used it
    mg::platform::CommandResult r = mg::platform::runCommand("git", all, opt);
    ProcessResult res;
    res.rc = r.exitCode;
    res.out = std::move(r.out);
    return res;
}

ProgramResult runProgram(const std::string& program, const std::vector<std::string>& args,
                         const std::filesystem::path& cwd, const std::optional<std::string>& stdinText) {
    mg::platform::CommandOptions opt;
    opt.stdinText = stdinText;
    opt.workingDirectory = cwd;
    mg::platform::CommandResult r = mg::platform::runCommand(program, args, opt);
    ProgramResult res;
    res.rc = r.exitCode;
    res.out = std::move(r.out);
    res.err = std::move(r.err);
    return res;
}

}  // namespace mgledger
