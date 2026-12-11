# Feature Specification: Rename top-level round test files

**Feature Branch**: `round8/specs-r1` (spec folder `specs/1186-mg-1186-rename-top-level-round-test-files`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1186 (allocated from the engineering allocation draft, section F3; priority P2; kind new; batch R1).
Owner, PM session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"tests/round3_*..round5_*.cmake and tests/r6_*.cmake (21 files) renamed by purpose; includes updated." Acceptance as
drafted: "must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new". Predecessors:
MG-1185 (the check and ratchet), MG-1033 (tests/r6 and tests/r7 capability moves; this feature uses the same purpose
names) and research RP-233 (shared allow-list).

Measured on `55de8ff06` (read-only): 22 top-level files carry a round marker, not 21: `round3_ux`, `round4_ai_flow`,
`round4_ai_song`, `round4_docs`, `round4_online`, `round4_workspace`, `round5_campaign`, `round5_handoff`,
`round5_journeys`, `round5_judge`, `round5_listening`, `round5_prompt_kit`, `round5_refused_plan`,
`round5_register_planner`, `round5_song_album_guide`, `round5_songwriter_guide`, `r6_adherence`, `r6_campaign_guards`,
`r6_metric_validity`, `r6_mock_provider`, `r6_registry_report`, `r6_screen` (all `.cmake`). 21 are included from
`tests/CMakeLists.txt`; `round3_ux.cmake` is named from `tests/governance/CMakeLists.txt:417`. They register 54 tests,
14 of whose names carry a round marker (for example `core.r6_adherence_planted`). Other readers of these paths: the
ledger's recorded evidence (13 lines in `.autonomy/ledger.json`), `tests/repo_check/batches/r6-273.cmake` and
`r6-274.cmake`, and dated records under docs/lab.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the old -> new path map kept, and in what form? → A: One append-only file shared by every rename feature
  (MG-1186, 1187, 1188, 1195): `docs/lab/history-words/engineering-path-map.tsv` (engineering's files in the shared folder are named `engineering-*`), columns `old_path new_path feature`, one row per
  moved file, rows never edited or removed. This feature appends 22 rows.
- Q: Do the renamed files stay at the top of tests/ or move into capability folders? → A: They stay in `tests/` with
  purpose names (fewest reader changes); MG-1033's capability layout may move them later, adding its own map rows.
- Q: What if the `round3_ux.cmake` include in the governance folder is not active today? → A: The test count must not
  change, so the rename repoints the include exactly as it behaves today (an inactive include stays inactive) and the
  agent reports it as a follow-up instead of turning tests on or off here.

## User Scenarios & Testing *(mandatory)*

The users are engineers reading `tests/` (who should see what a file tests, not which round added it) and the gate,
which must run exactly the same tests after the rename.

### User Story 1 - Purpose names for the 22 files (Priority: P1)

Each of the 22 files gets a name that says what it tests (for example `round5_judge.cmake` to a judge-tests name), and
every include and live reader points at the new name.

**Why this priority**: these are the first files a reader of `tests/` meets.

**Independent Test**: after the change no tracked top-level `tests/*.cmake` path carries a round marker, and the
configured test list is the same set of names as before.

**Acceptance Scenarios**:

1. **Given** the renamed tree, **When** the round-wording inventory runs, **Then** no path row and no live line row
   remains for the 22 renamed files' paths and their include lines.
2. **Given** the trees before and after, **When** `ctest -N` lists the tests of a configured Release build, **Then**
   the counts are equal and the sorted name lists are identical.

---

### User Story 2 - Old paths still resolve for records (Priority: P1)

Recorded evidence (ledger records, gate manifests, dated docs) still names the old paths. A committed old -> new path
map lets anyone find the new file; recorded files are not rewritten.

**Why this priority**: the ledger and gate manifests are evidence; they must stay byte-identical and still readable.

**Independent Test**: every one of the 22 old paths appears exactly once in the map with an existing new path.

**Acceptance Scenarios**:

1. **Given** the map, **When** the check of this feature runs, **Then** each old path maps to exactly one tracked new
   path and no new path is used twice.
2. **Given** `mg_ledger validate` and `mg_ledger registration-unchanged` before and after, **When** both run, **Then**
   both give the same result as before.

### Edge Cases

- A test name inside a renamed file carries a round marker (14 names): names are evidence keys, so this feature does
  not rename them; MG-1165 renames them with its old -> new name map. Those lines stay counted by the ratchet until
  MG-1165.
- `round3_ux.cmake` is named from the governance folder's CMake file while it lives in `tests/`: that file is pulled in
  with `include()` from tests/CMakeLists.txt:46, so its current source folder is `tests/` and the include is live
  (plan research R2); the name changes and the test count stays equal.
- `round3_ux.cmake` and `round5_handoff.cmake` register no test (comments only): they are renamed like the others;
  deleting them is left to MG-1033 and reported as a follow-up.
- The backlog scope line says 21 files; the measurement above gives 22 (`round3_ux` was missed); 22 is used.
- A file on the registration list or pinned by a recorded hash is not renamed (none of the 22 is expected to be; the
  plan checks with mg_ledger and the allow-list before renaming).
- A purpose name that collides with an existing file or with an MG-1033 capability name is refused; the plan picks
  another.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 22 files MUST be renamed (history-preserving move, `git mv`) to the name given in the plan's
  research R1 table, which describes what it tests and carries no round marker (MG-1184 word lists); the content of
  each file MUST change only in comments and internal variable names that carry a round marker; test names, labels,
  commands, properties and conditions MUST stay byte-identical.
- **FR-002**: Every live include and reader of an old path MUST point at the new path: the 22 include lines (21 in
  `tests/CMakeLists.txt`, 1 in `tests/governance/CMakeLists.txt`), the comments naming them in
  `tests/repo_check/batches/r6-273.cmake` and `r6-282.cmake`, and any live engineering doc. Mentions in docs/lab
  outside docs/lab/engineering are research's (RP-235) and dated records; this feature does not edit them, and the
  path map resolves them.
- **FR-003**: The set of registered CTest names MUST be unchanged: `ctest -N` count old = new and the sorted name lists
  identical. No CTest name or label is renamed here.
- **FR-004**: The change MUST append 22 rows (one per file) to the shared append-only path map
  `docs/lab/history-words/engineering-path-map.tsv` (`old_path new_path feature`).
- **FR-005**: Recorded and frozen files MUST NOT be edited: the ledger, gate manifests, gated specs/ folders, dated
  docs/lab records and the 23 registration paths; `mg_ledger registration-unchanged` passes.
- **FR-006**: After the change `governance.no_round_wording` MUST report 0 live matches for the paths of the 22 files
  and their include lines (the 14 test-name lines inside them stay live until MG-1165, see Edge Cases), and the `tests`
  ratchet values MUST be lowered to the live lines and paths measured by MG-1184's `--summary` after the change
  (`--lower-ratchet`).
- **FR-007**: The 22 files MUST stay in `tests/` with purpose names; an include that is inactive today MUST stay
  inactive (reported as a follow-up), so the test count is unchanged.

### Key Entities

- **Path map row**: old path, new path, feature id (shared append-only file).

## Success Criteria *(mandatory)*

- **SC-001**: 0 top-level `tests/*.cmake` file names carry a round marker (MG-1184 word lists) after the change (22 before).
- **SC-002**: Test count and names identical before and after (difference 0).
- **SC-003**: 22 of 22 old paths resolve through the map.
- **SC-004**: 0 bytes changed in recorded, frozen or registration files.

## Assumptions

- Purpose names follow MG-1033's capability names where one fits; otherwise a short plain name of what the file
  checks.
- The gate's `ctest -N` comparison uses the Release preset; Linux and macOS registration is the same file set.
- Old test names stay until MG-1165; their lines count against the ratchet until then.
- Depends on MG-1184 (inventory and word lists) and MG-1185 (check and ratchet); purpose names follow MG-1033 where
  one fits.
