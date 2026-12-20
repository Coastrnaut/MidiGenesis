# Quickstart (MG-2181)

Build `mg_core_tests` and `mg_qt_tests`, then:

    ctest --preset agent-ninja-release -R "backlog.cap_0543|core.workspace_guard" --timeout 900

Qt checks run with QT_QPA_PLATFORM=offscreen. Expected: all pass; each prints its case name and OK.
