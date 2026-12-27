# Research: MG-1564

- R1 First-axis lock vs MG-421: MG-421 re-evaluates the larger displacement on every move, so a drag that wanders vertically flips to pitch. The new option fixes the axis once; 6 px matches common drag thresholds and stays below one row at default zoom. Alternative (hysteresis on MG-421) rejected: still drifts.
- R2 Locked notes as cursor stops: a separate cursor order keeps selection rules unchanged (locked notes are never selected), so no edit path can reach them. Alternative (select locked notes and refuse on edit) rejected: many edit paths would need new checks.
- R3 Finding open: activating the first note's track replaces today's whole-finding refusal; the second note is shown in the status line when outside the scope.
- R4 AC-1/AC-2: cited from backlog.cap_0192.ac03 (registered at tests/qt/CMakeLists.txt:985); no work.

## Places (moved from spec.md)

- cap_0192.ac03 registration: tests/qt/CMakeLists.txt:985 (`mg_studio_tests test_theme_tokens systemContrastPairs`).
- The note cursor's editable notes: include/midigenesis/pianoroll/select.h:31-39.
- Opening a finding today: src/gui/pianoroll_raster.cpp:1822-1857.
- Shift's axis limit: include/midigenesis/pianoroll/gesture.h:89-91.
- The refusals for keys aimed at the cursor note: src/pianoroll/edit.cpp:169-170.
