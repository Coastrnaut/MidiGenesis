# Research: MG-1607

- Zip detection by signature, not extension: a renamed .mid that is a zip is caught; `.mxl` through the MusicXML reader already says what to do
  (musicxml_import.cpp:893). Alternative: extension list (rejected: misses renamed files).
- No folding: keeping every controller event preserves the song (FR-003, FR-008); "folded 0" is shown so the shape is ready for a later id.
  Alternative: fold duplicates (rejected: changes the score of existing imports).
- Meta type in `ImportWarning.value`: avoids parsing the message. `value` is printed only for placed codes (describeImportWarning), so no output
  changes. Alternative: a new field (rejected: wider change).
- Project limit worded at the import layer: `readText`'s message is pinned by a parity test (file_io_check.cpp:324-331). Alternative: change
  `readText` (rejected).
- Notation note only with the estimate: the person asked for guesses; imports without it keep the same report (studio message counts all
  warnings, mainwindow.cpp:2222). Alternative: always (rejected: changes every import's report).
- AC-3 and AC-7 need no change: MG-879 reports the tempo with value and tick; the key estimate weights the bass role (key_estimate.cpp:93).
