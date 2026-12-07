// Tree-owning command runner of the platform seam, POSIX part (MG-987; moved from tools/job_run/main.cpp, chore C6):
// the command replaces the runner (execvp), so the exit code and the process are the command's; no tree guarantee.
#include "midigenesis/core/platform.h"

#include <cstdio>
#include <unistd.h>

namespace mg::platform {

int runOwnedTree(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg_job_run <command> [args...]\n");
        return 2;
    }
    execvp(argv[1], argv + 1);
    std::perror("mg_job_run: execvp");
    return 127;
}

}  // namespace mg::platform
