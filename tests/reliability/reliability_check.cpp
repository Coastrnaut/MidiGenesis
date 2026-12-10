// MG-1092 (Round 8 F40-A): reliability cases (crash save, concurrent accepts, write failure, malformed SMF/MGL/JSON,
// process cleanup) and the fault-map check. Contract: specs/1092-mg-1092-fault-map-reliability-tests/contracts/.
//   reliability_check <case> [args]          case modes, each prints "reliability_check <case>: OK" on success
//   reliability_check crash_child|spawn_tree|hold_lock|exit_with ...   child modes started by the cases themselves
// A case that cannot run prints "SKIPPED: <reason>" and never prints OK (skipped is never a pass).
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "mg_test_main.h"
#include "rel_support.h"

namespace mgrel {
State& state() {
    static State s;
    return s;
}
}  // namespace mgrel

MG_TEST_MAIN_ARGS(reliability_check, int argc, char** argv) {
    using namespace mgrel;
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    const std::string launcher = mg::pathToUtf8(std::filesystem::absolute(std::filesystem::path(argv[0]), ec));
    // Child modes: their exit code is the result.
    if (mode == "crash_child") return crashChild(argc, argv);
    if (mode == "spawn_tree") return spawnTree(argc, argv);
    if (mode == "hold_lock") return holdLock(argc, argv);
    if (mode == "exit_with") return argc > 2 ? std::atoi(argv[2]) : 2;

    if (mode == "crash_loop") crashLoop(launcher);
    else if (mode == "crash_paused") crashPaused(launcher);
    else if (mode == "race_service") raceService();
    else if (mode == "race_queue") raceQueue();
    else if (mode == "write_faults") writeFaults();
    else if (mode == "write_real") writeReal();
    else if (mode == "malformed_smf") malformedSmf();
    else if (mode == "malformed_mgl") malformedMgl();
    else if (mode == "malformed_json") malformedJson();
    else if (mode == "process_tree") processTree(launcher);
    else if (mode == "process_temp") processTemp(launcher);
    else if (mode == "fault_map") faultMap(argc, argv);
    else if (mode == "fault_map_planted") faultMapPlanted(argc, argv);
    else if (mode == "paths_contain") pathsContain();
    else if (mode == "paths_links") pathsLinks();
    else if (mode == "paths_root") pathsRoot();
    else if (mode == "paths_device_names") pathsDeviceNames();
    else if (mode == "paths_unicode") pathsUnicode();
    else if (mode == "paths_unicode_cut") pathsUnicodeCut();
    else if (mode == "paths_round_trip") pathsRoundTrip();
    else {
        std::cerr << "usage: reliability_check <case> [args] (see tests/reliability/CMakeLists.txt)\n";
        return 2;
    }
    if (state().failures) {
        std::cerr << "reliability_check " << mode << ": " << state().failures << " failure(s)\n";
        return 1;
    }
    if (state().skipped) return 3;
    std::cout << "reliability_check " << mode << ": OK\n";
    return 0;
}
