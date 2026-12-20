# Quickstart: Piano roll in the system high-contrast colours

1. Build `mg_studio_tests` and `mg_core_tests` (agent Ninja Release preset, through the build token).
2. Run `ctest --preset agent-ninja-release -R "backlog.cap_0192.ac03|core.pianoroll_palette$"` with
   QT_QPA_PLATFORM=offscreen (set by the test) and a timeout.
3. Expected: the roll's background, text, grid, selected outline and playhead equal the simulated system pairs while
   the simulated high-contrast theme is on; token colours return when it is off or an explicit Light/Dark choice is
   made. See [contracts/system-contrast.md](contracts/system-contrast.md).
