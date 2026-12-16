# Implementation Plan: MG-3056

New `include/midigenesis/analysis/playing_report.h` and `src/analysis/playing_report.cpp` (core, no Qt). Shown by `src/cli/main.cpp`, `src/mcp/tools/evaluation_tools.cpp`, `src/orchestration/song_tools.cpp` and `src/gui/panels.cpp` (label `qualityPlaying`, capability map). MG-2999 extends the same files.

**Constitution check**: core free of Qt, no network, no judgement of quality. Pass.
