# Tasks: Metrics before and after a MIDI file round trip (MG-1871)

**Input**: Design documents from `specs/1871-mg-1871-daw-round-trip-researcher-present/`
**Tests**: requested by the spec (FR-008: `daw.smf_roundtrip_metrics_table`).

## Phase 1: Setup

- [X] T001 Confirm the studio export's mid path (`compositionToSmf` V3 + `writeSmf`, no song marks, mark or licence by default) in src/cli/studio/studio_album_export.cpp and the Midi branch of `readLegacy` in src/workspace/legacy_import.cpp are the file and reader the round trip reuses

## Phase 2: Foundational

- [X] T002 Factor the Midi branch of `readLegacy` into `readLegacyMidiBytes(const std::vector<std::uint8_t>& bytes, const std::string& fileName, const midi::OpenOptions& open = {})` in src/workspace/legacy_import.cpp and declare it in include/midigenesis/workspace/legacy_import.h; `readLegacy` reads the file and calls it (same results for files)

## Phase 3: User Story 1 - See which metrics a MIDI round trip changes (P1)

**Goal**: `studio metrics --smf-roundtrip` returns the round-trip block.
**Independent test**: `ctest -R "^daw\.smf_roundtrip_metrics_table$"`.

- [X] T003 [US1] In src/cli/studio/studio_album_export.cpp `cmdMetrics`: refuse `smf_roundtrip` with `seeds` as `studio.usage.smf_roundtrip` (exit 2) before anything is computed; with the option, write the snapshot score with `compositionToSmf(V3)` + `writeSmf`, re-read with `ws::readLegacyMidiBytes(bytes, "song.mid")`, build rows (`id`, `original` number or null, `reread` number or null, `changed`: exactly one side unknown, or both known and unequal) in the original report's registry order, `changed_count`, `smf_bytes`, `smf_sha256`, `interpretation` "diagnostic, not quality" and `table` (header `metric | original | re-read | changed`, numbers with 6 significant digits, `unknown` for null, `changed` or empty last column) under `result.smf_roundtrip` with schema `mg.studio.smf_roundtrip_metrics/1`; output without the option unchanged
- [X] T004 [US1] In the same file `metricsCatalog()`: add the `smf_roundtrip` boolean parameter, the optional `smf_roundtrip` output object and two examples (the plan with `--smf-roundtrip` exit 0; with `--seeds 1 --smf-roundtrip` exit 2)
- [X] T005 [US1] Create tests/daw/SmfRoundtripMetrics.cmake (beside the other daw.* drivers): run `studio metrics --smf-roundtrip`, `studio metrics`, `studio export --format mid` and `studio metrics --input song.mid` on examples/morning_canon.mgl; require one row per registered metric, changed_count >= 1 and equal to the marked rows, original == the plain metrics, reread == the song.mid metrics, changed flags consistent; then run the same check with the re-read column replaced by the original column and require it to fail; print `smf_roundtrip_metrics: OK (<n> metrics, <k> changed, planted self-comparison caught)`
- [X] T006 [US1] Register `daw.smf_roundtrip_metrics_table` in tests/daw/CMakeLists.txt (PASS_REGULAR_EXPRESSION on the OK line, TIMEOUT 300)

## Phase 4: Polish and governance

- [ ] T007 Regenerate tests/resources/generated/reference/cli/command-catalog.md and the CLI reference with their writers and run the studio catalog checks
- [ ] T008 Add a reviewed tests/r6/end_user_paths/honesty-reasons.json entry for SmfRoundtripMetrics.cmake; regenerate the interface index (new schema literal) and check both governance tests
- [ ] T009 Build the needed targets through the build token and run the targeted tests: the new test, the studio catalog tests, the workspace legacy import tests and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Implementation strategy

One story; MVP is T002-T006; T007-T009 keep governance green.
