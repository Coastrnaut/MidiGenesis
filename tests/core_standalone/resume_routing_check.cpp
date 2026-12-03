// Qt-free MG-494 resume/retry routing check: links only mg_core, runs in every preset including core-only. Scenarios
// (tests/core_standalone/resume_routing_scenario.h) on the memory store: the crash-point matrix of a durable three-turn
// tool loop (no repeated paid call; one explicitly authorized re-send per lost answer; a state-changing tool never runs
// twice; nondeterminism marked), turn failure outcomes and bounds, one charge across the journal and ledger views with
// an adopted reservation, budget renewal, and the orchestration resume overview and provider switch. Mocks only.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "resume_routing_orch_scenario.h"
#include "resume_routing_scenario.h"

MG_TEST_MAIN(resume_routing_core_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"tool loop crash matrix",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::toolLoopMatrix([&]() -> mg::ws::WorkspaceStore& { return store; }, [] {});
         }},
        {"tool loop failures",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::toolLoopFailures([&]() -> mg::ws::WorkspaceStore& { return store; }, [] {});
         }},
        {"tool loop edge cases",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::toolLoopEdges(store);
         }},
        {"linked charge",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::linkedCharge([&]() -> mg::ws::WorkspaceStore& { return store; }, [] {});
         }},
        {"retry chain with linked reservations",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::retryChainLinked([&]() -> mg::ws::WorkspaceStore& { return store; });
         }},
        {"budget renewal",
         [] {
             mg::ws::MemoryWorkspaceStore store;
             return resume_routing::budgetRenewal([&]() -> mg::ws::WorkspaceStore& { return store; });
         }},
        {"resume overview and provider switch", [] { return resume_routing::overviewAndSwitch(); }},
    };
    for (const auto& c : cases) {
        const std::string err = c.run();
        if (!err.empty()) {
            std::fprintf(stderr, "resume_routing_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("resume_routing_check: %s passed\n", c.name);
    }
    std::printf("resume_routing_check: OK\n");
    return 0;
}
