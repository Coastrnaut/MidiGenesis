# Quickstart: MG-1549
Build `mg_qt_tests` and `mg_core_tests` (through the build token), then run
`ctest --preset agent-ninja-release -R "cap_0185|album.transition_detectors|generator_browser" --timeout 900` with
QT_QPA_PLATFORM=offscreen. Expected: audition plays within 1 s with the song unchanged; a slow preparation keeps every
event-loop turnaround under 100 ms and a repeat click cancels; 2-bar windows find planted 2-bar devices that 1-bar
windows miss; default reports unchanged. Contract: [contracts/preview-audition.md](contracts/preview-audition.md).
