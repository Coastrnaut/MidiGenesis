# Feature Specification: Rename round test sub-folders

**Feature Branch**: `round8/specs-r1` (spec folder `specs/1188-mg-1188-rename-round-test-sub-folders`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1188 (allocated from the engineering allocation draft, section F3; priority P2; kind new; batch R1).
Owner, PM session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"tests/governance/r6, r7, r8, tests/ledger_cpp/r8, tests/journeys/r6 (128 files) by purpose. Research B25: tests/r6 and
tests/r7 (3,301 files) lose their round names through MG-1033's capability moves; this row checks none remain."
Acceptance as drafted: "`governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; 0
tests/r[5-8] or tests/round* folders remain after MG-1033." Predecessors: MG-1185 (check and ratchet), MG-1033
(tests/r6, tests/r7 capability moves) and research RP-233 (shared allow-list).

Measured on `55de8ff06` (read-only, holdout excluded; "live readers" are tracked files outside specs/, .autonomy and
docs/lab that name the folder path, "records" are files in docs/lab and .autonomy that do):

| Folder | Files | Live readers | Records |
|---|---|---|---|
| tests/governance/r6 | 1 | 0 | 3 |
| tests/governance/r7 | 31 | 28 | 17 |
| tests/governance/r8 | 88 | 37 | 11 |
| tests/ledger_cpp/r8 | 6 | 1 | 0 |
| tests/journeys/r6 | 4 | 5 | 8 |
| **Total** | **130** (drafted 128) | 71 | 39 |

Top-level round folders still present before MG-1033: `tests/r6` (3,220 files), `tests/r7` (71), `tests/r8` (1; not in
the drafted row, added here).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where does the old -> new path map go? → A: The shared append-only file `docs/lab/history-words/engineering-path-map.tsv`
  (`old_path new_path feature`, MG-1186's file; engineering's files in the shared folder are named `engineering-*`); this feature appends one row per moved file.
- Q: What happens to a file that a recorded hash, a `*frozen.json` or the registration list pins? → A: It stays at its
  old path; an allow-list row (`file`, its path, reason `hash-pin`, `frozen-record` or `registration` from MG-1184's published list) keeps it, and a
  short README in its folder points to the new folder. "0 in its area" counts live matches after the allow-list, so a
  kept file does not block the feature; the map gets no row for it.
- Q: Is the "no top-level round test folder" guard a new CTest? → A: No. It is part of `governance.no_round_wording`
  (path rows under tests/ are live matches), so this feature adds no test and the test count stays equal.

## User Scenarios & Testing *(mandatory)*

The users are engineers navigating `tests/` and the gate, which must run the same tests after the moves.

### User Story 1 - Purpose names for the five sub-folders (Priority: P1)

Each of the five folders moves to a name that says what its tests check (for example `tests/governance/r8` to the
capability its checks guard, split into several folders where its files guard different things). Every live reader
points at the new path.

**Why this priority**: these folders hold the governance and ledger checks engineers read most.

**Independent Test**: after the change none of the five paths exists, every moved file's blob hash is unchanged
unless it had to change a path inside it, and the test list is identical.

**Acceptance Scenarios**:

1. **Given** the moved tree, **When** the round-wording inventory runs, **Then** it reports 0 path rows under
   tests/governance, tests/ledger_cpp and tests/journeys.
2. **Given** a configured Release build before and after, **When** `ctest -N` lists tests, **Then** the counts are
   equal and the sorted names identical.

---

### User Story 2 - No top-level round test folder remains (Priority: P1)

After MG-1033 lands, the check of this feature confirms that no `tests/r5`..`tests/r8` or `tests/round<N>` folder
remains, and fails naming any that does.

**Why this priority**: research B25 asked for a guard so the 3,301 moved files do not come back under round names.

**Independent Test**: a planted `tests/r9x/` is not a round folder (passes); a planted `tests/r7/a.cmake` fails.

**Acceptance Scenarios**:

1. **Given** a planted file under `tests/r7/`, **When** the check runs, **Then** it fails and names `tests/r7/`.
2. **Given** the tree after MG-1033 and this feature, **When** the check runs, **Then** it reports 0 round folders under
   tests/.

---

### User Story 3 - Records still resolve (Priority: P2)

A committed old -> new path map covers every moved file; the 39 record files are not edited.

**Independent Test**: each moved file's old path appears once in the map with an existing new path; pinned files that stay are allow-listed instead.

**Acceptance Scenarios**:

1. **Given** the map, **When** this feature's check runs, **Then** every moved file's old path resolves to a tracked new path (130 less any pinned file that stays).

### Edge Cases

- A file pinned by a recorded hash or named in a `*frozen.json` or on the registration list stays where it is with a
  pointer (README naming the new folder); the allow-list keeps it with its reason, so it does not count against "0 in
  its area". The plan lists any such file before moving.
- CTest names registered from these folders (for example `governance.r8_*`, `research.r7_equiv_*`) are evidence keys:
  this feature does not rename them; MG-1165 does with its old -> new name map.
- Expected-output fixtures that print their own path: the expected text changes with the path, and the change is
  shown in the diff with the map.
- Fixture folders `tests/fixtures/r6|r7|r8|round5` are MG-1187's, not this feature's.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tracked file of the five folders (130 at the measurement on `55de8ff06`, plus any file added to them
  before the move, for example MG-1184/1185 fixtures under tests/governance/r8) MUST move (history-preserving,
  `git mv`) to the purpose-named folder given in the plan's research R1 table, with no round marker; file contents MUST change only where they name their own or a sibling's path, or carry a round marker in a
  comment or internal variable.
- **FR-002**: Every live reader MUST point at the new paths; records MUST NOT be edited. A live reader is a tracked
  file outside specs/, .autonomy and docs/lab that names a moved path, plus living files under docs/lab/engineering;
  a record is any other file under docs/lab or .autonomy that names one (71 and 39 at measurement). The lists are
  re-taken with plain fixed-string `git grep` at implement time.
- **FR-003**: The registered CTest names MUST be unchanged: `ctest -N` count old = new and identical sorted lists. No
  CTest name or label is renamed here.
- **FR-004**: The change MUST append one row per moved file to the shared append-only path map
  `docs/lab/history-words/engineering-path-map.tsv` (`old_path new_path feature`); pinned files that stay get no row.
- **FR-005**: `governance.no_round_wording` (no new CTest) counts every path under a folder whose name matches MG-1184's
  word lists (plain comparison, no regex) as a live path row. Until MG-1033 lands, the `tests` ratchet allows the
  measured rows of `tests/r6`, `tests/r7` and `tests/r8`, so the check passes; after MG-1033 and the ratchet lowered to
  0 for them, any `tests/r5/`..`tests/r8/` or `tests/round<N>/` folder fails the check.
- **FR-006**: Registration paths, gated specs/ folders, `*frozen.json`-named and hash-pinned files MUST NOT be renamed;
  `mg_ledger registration-unchanged` passes.
- **FR-007**: After the change the `tests` ratchet values MUST be lowered to the live lines and paths measured by
  MG-1184's `--summary` after the move (`--lower-ratchet`).

### Key Entities

- **Path map row**: old path, new path, feature id (shared append-only file).

## Success Criteria *(mandatory)*

- **SC-001**: 0 of the five round sub-folders remain (5 before).
- **SC-002**: Test count and names identical (difference 0).
- **SC-003**: Every moved file resolves through the map; 0 record files changed (`git diff --name-only` against the
  base lists no record file; `mg_ledger registration-unchanged` passes).
- **SC-004**: After MG-1033 (not this feature's work), 0 top-level round test folders (3 before: r6, r7, r8); this
  feature only provides the check.

## Assumptions

- Purpose names are the plan's research R1 table (MG-1033 has not landed); when MG-1033 moves them again it adds its
  own map rows.
- Depends on MG-1184 (word lists, inventory), MG-1185 (check, ratchet), MG-1186 (the map file) and MG-1033 (top-level
  folders).
- If MG-1033 has not landed when this feature is implemented, FR-005's "0 folders" part waits for it and the check
  starts in ratchet mode for those folders (MG-1185).
- Old CTest names stay until MG-1165 and count against the ratchet until then.
