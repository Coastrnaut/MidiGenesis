# Quickstart (MG-1834)

Build `mg_qt_tests`, then (QT_QPA_PLATFORM=offscreen is set by the test registration):

    ctest --preset agent-ninja-release -R "backlog.cap_0329" --timeout 900

Expected: both pass.
