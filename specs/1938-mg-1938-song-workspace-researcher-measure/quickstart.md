# Quickstart (MG-1938)

    ctest --preset agent-ninja-release -R "backlog.cap_0392.ac01_locality_count" --timeout 900
    ctest --preset agent-ninja-release -R "backlog.cap_0392.ac01_fault_recovery_tally" --timeout 3600

The second runs the five fault fixtures first (CTest fixtures). Expected: 0 of N changed for every fixture edit, 1 for
the planted change; recovered equals injected, injected above 0.
