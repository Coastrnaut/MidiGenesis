# Research: MG-3000

- Decision: a report beside the metrics, not a metric. Rationale: decision 325 forbids new registry rows; the CHART reads registry values only, so nothing it reads changes. Alternatives: registry metrics per role (rejected: needs a ruling and changes counts and cards).
- Decision: accent = velocity at least track median + 10. Rationale: relative to the part, so a quiet part still shows its accents; a fixed velocity (>= 100, as `rhythm_relationship.h` uses for kicks) would mark every note of a loud part. Alternatives: metric position accents (rejected: that is the metre, not the playing). Convention, stated in the output.
- Decision: local key by the same notes-only estimate as `section_cadence.cpp` `localKeyOf` (MG-2035), per section or 8-bar window. Rationale: one reading across reports. Alternatives: a sliding window (rejected: a second key reading that would disagree with section cadences).
- Decision: repeat the 12-line `localKeyOf` routine in the new module instead of exporting it. Rationale: section_cadence.cpp and its tests stay untouched; the test checks agreement. Alternative: move it to a shared header (fine later as a refactor).
- Decision: coverage shares over the song length of FR-010. Rationale: one denominator for all three readings.
- Decision: output only in `analyze` without `--all`. Rationale: `--all` is compared byte for byte (tests/cli/CMakeLists.txt line 568 parity test); MG-3056 used the same guard.
- Decision: no schema literal in the JSON part. Rationale: no interface-index change; the part is a sub-object of the `analyze` output.
