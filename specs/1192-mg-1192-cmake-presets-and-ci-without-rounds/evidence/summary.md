# MG-1192 evidence

- Before: 145 live lines across cmake/, .github/, CMakePresets.json and CMakeLists.txt (inventory-before.tsv).
  After: 68 (cmake 55, .github 12, CMakeLists.txt 1, CMakePresets.json 0; summary-after.txt). kinds.tsv: 73 kind 1
  (reworded), 10 kind 5 (other meaning: `round_trip`, `round like` added to engineering-other-meanings.txt;
  `round(`, `[math]::round(` and `round trip` were already there), 47 kind 4 (kept paths and the recorded-archive
  schema string `mg.r7.recorded_archives/1`, written to tests/r6/recorded-archives.json), 36 kind 2/3 (test and
  sub-command names).
- T011/T012 skipped: MG-1165's map has not landed (no map file on this branch or origin/main), so test and sub-command
  names stay on the ratchet (spec Assumptions).
- Schema: cmake/integration_review.cmake accepts `mg.integration/2` and the older string read from
  cmake/integration_review_legacy_schema.txt (allow-list `file` row, reason `kept-name`); the test writers use
  `mg.integration/2` and one case writes the older string and must pass (governance.r8_integration_allowed_paths).
- `ctest -N`: 2342 before and after, sorted names identical. `cmake --list-presets=all`: identical (only a
  description and a displayName changed). CI selections (regexes, serial lists, .github/macos known-failure lists):
  identical (selections-before/ = selections-after/).
- Ratchet lowered with `--lower-ratchet` (cmake 120 -> 55, .github 18 -> 12, CMakeLists.txt 5 -> 1, CMakePresets.json
  2 -> 0; other areas fell with the two new other-meaning phrases).
- ADRs 0001, 0007, 0008 (research wave-2 record, reword request): four body lines changed as research proposed; headings,
  status, Rules and numbers unchanged.
