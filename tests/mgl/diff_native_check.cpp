// MG-3621 (F14): native leg of the differential harness (scripts/experiments/review/tests/differential_test.py).
// Usage: diff_native_check <industrial|funk> <chart-file>...
// Prints one line per file: the file name, a tab, then chart::checkJson(chart::checkChart(bytes)) as canonical JSON.
// The harness compares that object with `studio chart check --json` (CLI) and MCP chart.check over stdio. Reads only.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"

MG_TEST_MAIN_ARGS(diff_native_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("diff_native_check: FAIL usage: diff_native_check <industrial|funk> <chart-file>...\n");
        return 1;
    }
    const auto dialect = mg::chart::dialectFromName(argv[1]);
    if (!dialect) {
        std::printf("diff_native_check: FAIL the dialect is industrial or funk\n");
        return 1;
    }
    for (int i = 2; i < argc; ++i) {
        std::ifstream in(mg::pathFromUtf8(argv[i]), std::ios::binary);
        if (!in) {
            std::printf("%s\tERROR unreadable\n", argv[i]);
            continue;
        }
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const auto j = mg::chart::checkJson(mg::chart::checkChart(text, *dialect));
        std::printf("%s\t%s\n", argv[i], j.dump().c_str());
    }
    std::fflush(stdout);
    return 0;
}
