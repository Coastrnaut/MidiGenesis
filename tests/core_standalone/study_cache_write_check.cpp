// MG-1330 (CAP-0044, AC-4): writes the study usage rows of planted requests. tests/evidence/token_bound/cache_write.cmake
// runs this, then reads the file with mg_evidence. Usage: study_cache_write_check <file>
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>

#include "midigenesis/orchestration/fullsong_records.h"

MG_TEST_MAIN_ARGS(study_cache_write_check, int argc, char** argv) {
    if (argc != 2) return std::printf("study_cache_write_check: needs the output file\n"), 2;
    mg::ai::TokenUsage u;
    u.reported = true;
    u.inputTokens = 100, u.cacheReadInputTokens = 5, u.outputTokens = 7;
    u.cacheCreationInputTokens = 30, u.cacheCreation1hInputTokens = 10;
    u.serviceTier = "standard";
    std::ofstream out(argv[1], std::ios::binary);
    out << mg::orch::kUsageHeader << "\n"
        << mg::orch::usageRow("r1", "L1", 100000, u) << mg::orch::usageRow("r2", "L1", 100000, mg::ai::TokenUsage{});
    out.close();
    if (!out) return std::printf("study_cache_write_check: cannot write\n"), 1;
    std::printf("study_cache_write_check: written\n");
    return 0;
}
