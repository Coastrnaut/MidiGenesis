# Feature Specification: Plain identifiers in include/ and the Qt-free core

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1189-mg-1189-plain-identifiers-in-include-and-qt-free`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1189 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"round-named identifiers in include/ and src/core..export renamed; any persisted string (schema/file keys) kept or
migrated with a versioned migration test." Acceptance as drafted: "must match `governance.no_round_wording` = 0 in its
area and `ctest -N` test count old = new; old project files still load (migration test)". Predecessors: MG-1185 (the
check and its ratchet, on MG-1184's inventory, word lists and shared allow-list) and MG-1029 (the mg_core module
units, whose folder names this feature leaves as they are). Successor: MG-1190 (the rest of src/, same rule).

"src/core..export" means the seven Qt-free core folders the constitution names: `src/core`, `src/midi`, `src/theory`,
`src/generators`, `src/analysis`, `src/evolution`, `src/export`. `include/` means every header under
`include/midigenesis/`. Measured on `c034e1d7c` (read-only, a plain case-blind word search, the inventory gives the
exact numbers): about 248 lines in 164 header files and 167 lines in 65 source files carry a round word. Almost all of
them are comments: history tags such as "MG-922 (Round 7 G4)", paths of dated engineering records under
`docs/lab/engineering/rounds/` and CTest names such as `governance.r6_stats_parity`. A few are code: the path
constants of `include/midigenesis/theory/fixtures.h` and `analysis/metric_cards.h`, text written into generated files
(for example the `r6_id` key of the critique-set manifest and the headings of the metric-card pages), and the rounding
helpers `pyRound6` and `round6` (55 uses), which mean "round to six decimals", not a project round.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Does a renamed public identifier keep an old-name alias? → A: No. The headers have no users outside this
  repository, so every user is updated in the same change and no alias is left (an alias would keep the round word).
- Q: What happens to plan ids such as `R6-211` or `R8F08-AC04` in comments? → A: When the same comment already names
  the MG id, the round-prefixed plan id is dropped; when it is the only id on the line it stays as an id, is counted
  and is listed as a kept line with reason `plan-id` in the evidence (no reason is invented for the allow-list).
- Q: Is a dated phrase like "Round 7 group G7a" reworded or removed? → A: Reworded to the group or feature id alone
  (for example "group G7a"), keeping any MG id; no history is deleted beyond the round word.
- Q: Which comes first, MG-1189 or MG-1190? → A: MG-1189, as the ledger orders it; a header rename updates its users
  in other `src/` folders in this change, and MG-1190 starts from the result.

## User Scenarios & Testing *(mandatory)*

The users are engineers reading the public headers and the core (who should see what code does, not which round added
it), and every user whose saved projects and recorded outputs must keep loading and staying byte-identical.

### User Story 1 - Plain comments and names in headers and core (Priority: P1)

History tags in comments lose their round word but keep the feature id (for example "MG-922 (Round 7 G4)" becomes
"MG-922 (G4)"), and any identifier carrying a round word gets a name that says what it does (planning found none apart
from the six-decimal rounding helpers, which keep their names as other-meaning uses).

**Why this priority**: the headers are the first code a reader meets; most matches are these comments.

**Independent Test**: after the change the inventory reports 0 live comment and identifier rows in the area, the build
is warning-free as before and the test list is identical.

**Acceptance Scenarios**:

1. **Given** the changed area, **When** the round-wording inventory runs, **Then** it reports 0 live rows of kinds
   `identifier` and comment text in `include` and the seven core folders, apart from the kept rows of FR-004 and FR-005.
2. **Given** the trees before and after, **When** `ctest -N` lists the Release tests, **Then** the counts are equal and
   the sorted names identical.

---

### User Story 2 - Saved files and recorded outputs unchanged (Priority: P1)

Any string that is written to or read from a file (project and workspace keys, schema ids, generated pages, manifest
keys) keeps its bytes, or is renamed only with a versioned migration that still reads the old form.

**Why this priority**: old projects must load and frozen outputs must stay byte-identical.

**Independent Test**: the existing old-project load tests and the frozen-output tests pass unchanged, and a new
migration test exists for every renamed persisted key.

**Acceptance Scenarios**:

1. **Given** an old project file and the fixtures the current load tests use, **When** they load after the change,
   **Then** they load as before.
2. **Given** a generator whose output is compared with a committed or hash-pinned file, **When** it runs after the
   change, **Then** the output bytes are identical.

### Edge Cases

- `pyRound6` and `round6` mean rounding to six decimals: they are other-meaning uses, not round wording. Their
  phrases go to MG-1184's other-meaning list (`engineering-other-meanings.txt`); the functions keep their names.
- A comment names a CTest test whose name carries a round word: test names are evidence keys renamed by MG-1165; the
  comment follows MG-1165's map when that has landed, else it stays and is counted.
- A comment or constant names a path under `docs/lab/engineering/rounds/`: those records move in MG-1195, which updates
  their readers; until then these lines stay and are counted (they are path references, not wording).
- Text written into a generated file that is committed or hash-pinned (critique-set manifest, metric-card and relation
  pages): kept byte-identical and covered by allow-list rows (reason `frozen-record` or `hash-pinned`).
- An identifier is part of the public header surface used by `src/` outside the area: the rename updates every user in
  the same change; MG-1190 does not need to repeat it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The area MUST be every tracked file under `include/` and under `src/core`, `src/midi`, `src/theory`,
  `src/generators`, `src/analysis`, `src/evolution` and `src/export`.
- **FR-002**: Every C++ identifier in the area whose name carries a round word (MG-1184 word lists) and is not an
  other-meaning use MUST be renamed to a name that says what it does; every use across the repository MUST be updated
  in the same change.
- **FR-003**: Every comment in the area that carries a round word only as history (a round tag next to a feature id or
  a plan section) MUST be reworded without the round word and keep the feature id; a round-prefixed plan id is dropped
  when the comment names the MG id, else kept and listed with reason `plan-id`.
- **FR-004**: A string that is persisted or compared with recorded bytes (project, workspace or schema keys, manifest
  keys, generated page text, path constants of frozen files) MUST keep its bytes, unless the plan names it for a
  rename; a renamed persisted key MUST come with a versioned migration that reads the old key and a test that loads
  an old file through it.
- **FR-005**: Lines that name a CTest test (MG-1165's) or a path under `docs/lab/engineering/rounds/` (MG-1195's) MUST
  stay as they are and are reported as follow-ups; other-meaning uses MUST be added to MG-1184's other-meaning list.
- **FR-006**: The set of registered CTest names MUST be unchanged: `ctest --preset windows-msvc-release -N`, test-name
  lines sorted, count and list identical.
- **FR-007**: The Qt-free core rule MUST hold: no change adds an include or link of Qt to the core folders, and
  `governance.qt_free_core` passes.
- **FR-008**: Outputs MUST be unchanged: every golden, frozen and hash-pinned output test passes unchanged, and the
  old-project load tests pass (at least `core.workspace_legacy_import_standalone`, `core.workspace_archive_import_standalone`,
  `core.project_large_import` and `mcp.stdio_legacy`).
- **FR-009**: After the change the inventory MUST report 0 live rows in the area outside the lines of FR-004 and
  FR-005, and the touched ratchet rows MUST be lowered to the after counts (`--lower-ratchet`).

- **FR-010**: A renamed identifier MUST NOT keep an old-name alias; every user in the repository MUST be updated in
  the same change.
- **FR-011**: Evidence MUST be kept in this spec folder's `evidence/`: `ctest-before.txt` and `ctest-after.txt`
  (Release preset, test-name lines sorted), `summary-before.txt` and `summary-after.txt` (inventory `--summary`) and
  `kept-lines.tsv` (FR-005 lines with reasons); the before files are taken before the first edit, the after files on
  the final commit.
- **FR-012**: A comment that holds both a history tag and a test name or dated path MUST lose only the history tag; the
  test name or path stays (FR-005).

### Key Entities

- **Rename row**: old identifier, new identifier, kind (function, constant, type, variable), files changed.
- **Kept line**: file, line, reason (persisted, test name, dated path, other meaning, plan id), owner; listed in
  `evidence/kept-lines.tsv`.

## Success Criteria *(mandatory)*

- **SC-001**: 0 live round-word identifiers and history comments in the area after the change: the inventory
  `--summary` live lines for the area equal the rows of `evidence/kept-lines.tsv` whose reason is not
  `other-meaning` (other-meaning lines are not live).
- **SC-002**: Test count and names identical before and after (difference 0).
- **SC-003**: 100% of the existing golden, frozen-output and old-project load tests pass with no expected file changed.
- **SC-004**: Every renamed persisted key (if any) has one migration test that loads an old file.

## Assumptions

- MG-1184's inventory and MG-1185's check and ratchet are merged before implementation.
- Folder names (`src/analysis` and so on) are not round-named and stay; MG-1029's module units are unchanged.
- MG-1190 does the same for the other `src/` folders after this feature.
