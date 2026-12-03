// Qt-free check of the request journal / provider budget ledger integration (MG-340/MG-485, migration 0006) on the
// memory reference store: one dispatched request is charged exactly once across the journal view, the ledger view and
// the single accounted total, including after both crash recoveries; DispatchPermit is move-only and single-use
// (static_asserts in budget_link_scenario.h plus runtime checks). Links only mg_core; runs in every preset.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>

#include "budget_link_scenario.h"

MG_TEST_MAIN(workspace_budget_link_core_check) {
    try {
        mg::ws::MemoryWorkspaceStore store;
        const std::string failure = budget_link::run([&]() -> mg::ws::WorkspaceStore& { return store; }, [] {});
        if (!failure.empty()) {
            std::fprintf(stderr, "%s\n", failure.c_str());
            return 1;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_budget_link_check: OK\n");
    return 0;
}
