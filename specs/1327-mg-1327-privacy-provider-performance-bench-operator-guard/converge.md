# MG-1327 converge

Date: 2026-12-24. Code commit: 093aafbf32 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE. backlog.cap_0041.ac01_whole_song_hatching_crossing_notes passed in the targeted run.

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/pianoroll/whole_song_bench.cpp:312 measureHatchedFrames (hatched overlay rows, 20 warm frames) | backlog.cap_0041.ac01_whole_song_hatching_crossing_notes |
| FR-002, FR-003 | whole_song_bench.cpp:360 crossingWindows (16 windows, each with a note starting before its left edge) | same |
| FR-004 | whole_song_bench.cpp:376 checkCrossingPresence (bench.missing_crossing) | same |
| FR-005 | the start-only culling renderer inside tests/core_standalone/whole_song_crossing_check.cpp (StartCullPlant) | same |
| FR-006 | the 33 ms comparison only on request in an optimized build | same |
| FR-007 | toolkit-free, nothing sent | same |
| FR-008 | registered name (TIMEOUT 900, RUN_SERIAL) | same |
| SC-001..SC-004 | rows printed; 17 views drawn in full; crossing notes present; plant fails | same |

Acceptance (seven fields):
```
PATH   none: an engineering bench, not reachable by a person (rule 4; no user path is claimed)
INPUT  the 100,000-note stress song with its 16 planted crossing notes
SEES   two timing rows and "crossing: 17 of 17 views complete"
STORED nothing
KILL   not applicable
NOT    the start-only culling renderer: bench.missing_crossing, exit not 0
TEST   backlog.cap_0041.ac01_whole_song_hatching_crossing_notes (RUN_SERIAL; the core step drops it, see core-step-dropped-tests.tsv)
```
Notes: the plant runs inside the test (no patch file needed for SC-004). Honesty entry whole-song-crossing-mg1327 added. No visible text. Checklist boxes are left to the outside reader.
