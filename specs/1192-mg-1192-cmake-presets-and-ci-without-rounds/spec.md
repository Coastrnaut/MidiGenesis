# Feature Specification: CMake, presets and CI without rounds

**Feature Branch**: `round8/specs-r1` (spec folder `specs/1192-mg-1192-cmake-presets-and-ci-without-rounds`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1192 (allocated from the engineering allocation draft, section F3; priority P2; kind new; batch R1).
Owner, PM session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"cmake/*.cmake, CMakePresets.json, root CMakeLists.txt, .github workflows." Acceptance as drafted: "must match
`governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; all three CIs green". Predecessors:
MG-1185 (check and ratchet), MG-1164 and research RP-233 (shared allow-list). Related: MG-1165 renames CTest names with
an old -> new name map; this feature follows that map wherever these files name tests.

Measured on `55de8ff06` (read-only; MG-1184 baseline, raw lines before allow-list and other-meaning rules): cmake 116
lines in 41 files, .github 31 lines in 4 files, CMakePresets.json 2 lines, root CMakeLists.txt 5 lines. The matches
fall into five kinds:

1. Round wording in comments ("Round 7 L2", "Round 8 F27-C") and round-plan ids next to an MG id (`R6-265`,
   `R8F27-AC02`, `R8F04-AC01`).
2. CTest names quoted in comments, regexes passed to ctest, serial lists and known-failure lists (for example
   `governance.r6_pin_manifest`, `core.r7_(note_identity|...)`, `research.r6_e15` in
   `.github/macos/known-test-failures-core.txt`).
3. Test-program sub-command names (`r7_stats_check`, `r6_studio_catalog_check`).
4. Persisted schema strings (`mg.r8.integration/1`, 4 lines) and paths of kept records
   (`docs/lab/engineering/rounds/round6/...`, `tests/repo_check/drivers/r6-269-tool-check.cmake`).
5. Other meanings (`[math]::Round(`, "round like it", `ROUND_TRIP`, "round trip"). ("fix round F1" is round wording,
   kind 1, reworded per the Clarifications.)

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is the new name of the persisted schema string `mg.r8.integration/1`? → A: `mg.integration/2`. Writers use
  the new string; readers accept both; one planted old-string file is loaded by a test.
- Q: How is a comment reworded when the round wording has no MG id beside it (for example "C48-1 (Round 7, ...)" or
  "fix round F1")? → A: Keep the chore or fix id (C48-1, F1), drop the round words, and add the MG id from the ledger
  where one is recorded; never invent an id.
- Q: Where do renamed test-program sub-commands get their old -> new rows? → A: In MG-1165's name map, as rows of kind
  `subcommand` beside its `test` rows (one map for every evidence key); the old sub-command stays an alias, so recorded
  commands still run.

## User Scenarios & Testing *(mandatory)*

The users are engineers reading the build and CI files, and the three CIs and the gate, which must behave exactly as
before.

### User Story 1 - Build and CI files read without rounds (Priority: P1)

A reader of `cmake/`, the presets, the root CMake file and the workflows sees MG ids and plain descriptions, not round
names or round-plan ids.

**Why this priority**: these files are the entry point for anyone building the project.

**Independent Test**: the round-wording inventory reports 0 live rows in the four areas; kind 4 and 5 rows are kept or
other-meaning with a reason.

**Acceptance Scenarios**:

1. **Given** the changed tree with MG-1165's map applied, **When** `governance.no_round_wording` runs, **Then** areas
   cmake, .github, CMakePresets.json and CMakeLists.txt each report 0 live lines and their ratchet values are 0
   (before MG-1165, only kind 2 and 3 lines remain, FR-008).
2. **Given** a comment "MG-841 (R6-265): gate runner", **When** the change is applied, **Then** it reads "MG-841: gate
   runner" (the MG id is kept, the round-plan id dropped).

---

### User Story 2 - Same tests, same CI results (Priority: P1)

The rename changes no behaviour: the same tests are registered, presets keep their names, and the Windows, Linux and
macOS CIs pass on the change.

**Why this priority**: the build and CI files drive every gate; a silent change would hide failures.

**Independent Test**: `ctest -N` before and after give the same count and names; three CI runs on the change are
green.

**Acceptance Scenarios**:

1. **Given** configured Release builds before and after, **When** `ctest -N` runs, **Then** count and sorted names are
   identical.
2. **Given** the change pushed to its branch, **When** windows-ci, linux-ci and macos-ci run, **Then** all three pass.
3. **Given** the preset list before and after, **When** `cmake --list-presets` runs, **Then** the preset names are
   identical (only descriptions or display names change).

### Edge Cases

- Test names (kind 2) and test-program sub-command names (kind 3) are evidence keys: they change only through
  MG-1165's old -> new name map (and a matching sub-command map with the old sub-command kept as an alias), in the
  same change as or after MG-1165; until then they stay counted by the ratchet.
- A ctest regex that names an old test must select the same tests after the rename; the plan compares the selected
  name lists before and after for every such regex.
- Persisted schema strings (`mg.r8.integration/1`): writers move to `mg.integration/2`, the old one is
  still read, and a test loads a file with the old string.
- Paths of kept records (docs/lab/engineering/rounds/..., registration paths) stay as they are; MG-1195 moves records
  and repoints these readers.
- CI workflow file names and job names already carry no round marker; they stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Round wording and round-plan ids in comments (kind 1) in cmake/*.cmake (including cmake/owner/),
  CMakePresets.json, the root CMakeLists.txt and .github/** MUST be removed or reworded; MG ids and chore or fix ids
  (C48-1, F1) MUST be kept, and an MG id MAY be added only when `.autonomy/ledger.json` records that MG id for the
  change the comment describes; no id is invented.
- **FR-002**: Test names (kind 2) and test-program sub-command names (kind 3) MUST change only by MG-1165's old -> new
  map; every renamed sub-command keeps its old name as an alias. Every ctest regex, serial list and known-failure list
  in the four areas (including `.github/macos/known-test-failures-core.txt`) MUST select, after the change, exactly the
  map's images of the names it selected before (`ctest -N -R` lists compared).
- **FR-003**: The persisted schema string `mg.r8.integration/1` MUST become `mg.integration/2` for writers (the test
  writers in tests/governance/r8/integration_common.cmake and integration_allowed_paths.cmake, or their MG-1188
  folder); the one reader, cmake/integration_review.cmake, MUST accept both and refuse any other value with a message
  naming both. The old string is kept in one line of one data file, `cmake/integration_review_legacy_schema.txt`, read
  by the reader and by the test that loads an old-string file; that file is kept by an allow-list `file` row with
  reason `kept-name`.
- **FR-004**: Paths of kept records and registration paths (kind 4) MUST NOT change here; they stay allow-listed.
- **FR-005**: Other meanings (kind 5) MUST be classified `other-meaning` by MG-1184's phrase list
  `docs/lab/history-words/engineering-other-meanings.txt` (adding `round_trip`, `[math]::round(` and `round like` if
  not already there), not reworded.
- **FR-006**: Preset names, workflow file names, job names and build outputs MUST be unchanged; `ctest -N` count old =
  new with identical names.
- **FR-007**: windows-ci, linux-ci and macos-ci MUST be green on the change before it is merged.
- **FR-008**: After the change the ratchet values for the four areas MUST be lowered to the measured live counts
  (`--lower-ratchet`): 0 when MG-1165 has landed; otherwise only the kind 2 and 3 lines remain, and they reach 0 in the
  change that applies MG-1165's map here.

### Key Entities

- **Sub-command map row**: kind `subcommand`, old test-program sub-command, new name (old kept as alias), held in
  MG-1165's name map.

## Success Criteria *(mandatory)*

- **SC-001**: 0 live round matches in the four areas once MG-1165's map is applied (raw baseline 154 lines in 47
  files); before that, only kind 2 and 3 lines remain live.
- **SC-002**: Test count and names identical; preset names identical (difference 0).
- **SC-003**: 3 of 3 CIs (windows-ci, linux-ci, macos-ci) green on the change's head commit.
- **SC-004**: An old-version integration review file (written by the test from
  `cmake/integration_review_legacy_schema.txt`) still loads (1 planted test passes).

## Assumptions

- MG-1165 lands before or with this feature; if it has not, kinds 2 and 3 wait and the feature ships kinds 1, 4 and 5,
  leaving the kind 2 and 3 lines on the ratchet (FR-008).
- MG-1164's ownership of round-named readers in engineering docs is not affected; this feature edits only the four
  areas.
- Compiled binaries are byte-identical unless a sub-command alias is added (kind 3, with MG-1165); the CMake scripts,
  preset descriptions and workflow comments change, and the schema reader gains one accepted value.
- Depends on MG-1184 (word lists, other-meaning file), MG-1185 (check, ratchet), MG-1165 (name map) and MG-1188 (the
  folder that holds the integration review tests).
