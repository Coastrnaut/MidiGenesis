# Quickstart: MG-2362
`ctest --preset agent-ninja-release -R "^backlog\.r8_089\.ac0[12]$|^test_mcp_harmony$|^governance\.interface_index$" -j 8 --timeout 900`
(Qt tests run with QT_QPA_PLATFORM=offscreen, set by the registration.)
