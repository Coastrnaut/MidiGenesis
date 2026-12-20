// G005 test executable mg_evidence_g005 (MG-1764): mg_evidence with one test-only operation, cell_peek/1, registered
// before the CLI runs. It is built only from tests/evidence and never enters the shipped catalog.
//
// cell_peek/1 reports what it finds in its private folder and cache at start (an earlier cell's leftovers would show
// here), then leaves a candidate file in both, so a later cell that could see them would report them.
#include "cli.h"
#include "proc.h"
#include "kit/ops/registry.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace {

using namespace mgevidence::kit;

int countEntries(const std::filesystem::path& dir, bool skipCache) {
    int n = 0;
    std::error_code ec;
    for (auto it = std::filesystem::recursive_directory_iterator(dir, ec); !ec && it != std::filesystem::recursive_directory_iterator();
         it.increment(ec)) {
        if (skipCache && it->path().filename() == "cache" && it.depth() == 0) {
            it.disable_recursion_pending();
            continue;
        }
        ++n;
    }
    return n;
}

OpOutcome opCellPeek(const OpContext& ctx) {
    OpOutcome o;
    const int work = countEntries(ctx.workDir, true);
    const int cache = ctx.cacheDir.empty() ? -1 : countEntries(ctx.cacheDir, false);
    std::ofstream(ctx.workDir / "candidate.txt") << ctx.attemptId << "\n";
    if (!ctx.cacheDir.empty()) std::ofstream(ctx.cacheDir / "cached.txt") << ctx.attemptId << "\n";
    o.artifactName = "peek.txt";
    o.artifact = "work_entries=" + std::to_string(work) + " cache_entries=" + std::to_string(cache) +
                 " cache_is_child=" + (ctx.cacheDir == ctx.workDir / "cache" ? "yes" : "no") + "\n";
    return o;
}

}  // namespace

int main(int argc, char** argv) {
#if defined(_WIN32)
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    if (argc > 0) mgevidence::setProgramPath(argv[0]);
    Operation op;
    op.id = "cell_peek";
    op.version = 1;
    op.mechanism = "none";
    op.route = "none";
    op.input = "none";
    op.output = "peek.txt: what the cell found in its private folder and cache (test only)";
    op.maxOutputBytes = 4096;
    op.fn = &opCellPeek;
    registerTestOperation(op);
    std::string out, err;
    const int rc = mgevidence::runCli(std::vector<std::string>(argv + 1, argv + argc), out, err);
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fwrite(err.data(), 1, err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    return rc;
}
