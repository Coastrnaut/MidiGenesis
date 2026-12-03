// Qt-free session integration gate (MG-376): links only mg_core, runs in every preset including core-only. The shared
// scenario (tests/core_standalone/session_gate_scenario.h) for the guided, collaborative and autonomous modes on the
// memory store; a restart drops every service and builds new ones on the same store (no shutdown step). No provider
// object is constructed; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "session_gate_scenario.h"

MG_TEST_MAIN(session_gate_core_check) {
    try {
        for (auto mode : {mg::ws::SessionMode::Guided, mg::ws::SessionMode::Collaborative, mg::ws::SessionMode::Autonomous}) {
            mg::ws::MemoryWorkspaceStore store;
            const std::string failure = session_gate::run(mode, [&]() -> mg::ws::WorkspaceStore& { return store; }, [] {});
            if (!failure.empty()) {
                std::fprintf(stderr, "%s mode: %s\n", std::string(mg::ws::sessionModeName(mode)).c_str(), failure.c_str());
                return 1;
            }
            std::printf("%s mode: crash, recovery, provider switch, manual edit - exact ids and committed versions, no request sent\n",
                        std::string(mg::ws::sessionModeName(mode)).c_str());
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("session_gate_check: OK\n");
    return 0;
}
