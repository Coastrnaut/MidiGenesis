# Quickstart: MG-983

Windows (verified here):
1. `cmake --list-presets` — parses; Windows list unchanged.
2. `ctest --preset agent-ninja-release -R "^(governance\.r7_linux_presets|governance\.qt_free_core|governance\.r7_fp_flags)$"` — 3/3 pass.
3. `git diff <base> -- CMakePresets.json` — added lines only.

Linux (UNVERIFIED on this host; first run by MG-993):
`cmake --preset linux-gcc && cmake --build --preset linux-gcc-release && ctest --preset linux-gcc-release`
(core only: `linux-gcc-core`, `linux-gcc-core-release`; Clang: `linux-clang*`).
