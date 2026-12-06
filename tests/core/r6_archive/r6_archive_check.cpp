// MG-676 (R6-023) Qt-free program of core.r6_archive_data_only and core.r6_archive_cross_version (core-only builds;
// full builds run r6_archive_sqlite_check, which adds the SQLite project store checks). Modes:
//   r6_archive_check data_only <work>
//   r6_archive_check cross_version <fixture dir> <work>
#include "mg_test_main.h"
#include "r6_archive_checks.h"

MG_TEST_MAIN_ARGS(r6_archive_check, int argc, char** argv) {
    namespace fs = std::filesystem;
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "data_only" && argc == 3) {
        rc = r6a::dataOnlyCore(mg::pathFromUtf8(argv[2]));
    } else if (mode == "cross_version" && argc == 4) {
        rc = r6a::crossVersionCore(mg::pathFromUtf8(argv[2]), mg::pathFromUtf8(argv[3]));
        if (rc == 0) std::printf("r6_archive_check: skipped: no project store (scenario 2.3 runs in full builds only)\n");
    } else {
        std::fprintf(stderr, "usage: r6_archive_check data_only <work> | cross_version <fixture dir> <work>\n");
    }
    if (rc == 0) std::printf("r6_archive_check: OK (%s)\n", mode.c_str());
    return rc;
}
