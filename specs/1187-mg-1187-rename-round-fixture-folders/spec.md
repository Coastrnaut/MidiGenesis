# Feature Specification: Rename round fixture folders

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1187-mg-1187-rename-round-fixture-folders`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1187 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"tests/fixtures/r6, r7, r8, round5 (404 files) moved to purpose names where no hash or registration path pins them;
pinned ones stay with a pointer." Acceptance as drafted: "must match `governance.no_round_wording` = 0 in its area and
`ctest -N` test count old = new; pinned fixture hashes unchanged". Predecessors: MG-1185 (the check and its ratchet,
built on MG-1184's inventory, word lists and shared allow-list) and MG-1035 (the test-fixture layout this feature's
purpose names follow).

Measured on `c034e1d7c` (read-only): the four folders hold 404 tracked files: `tests/fixtures/r6` 174
(`album-briefs`, `album-reuse`, `archive`, `e13`, `hardening`, `injection`, `main`, `midi_fidelity`,
`smf_plausibility`, `spend_safety`, `manifest.json`, `brief-targets.schema.json`, `README.md` and the sealed-set hash
file), `tests/fixtures/r7` 222 (`auto_trace`, `corpus`, `form_score`, `lab`, `lab_attributes`, `plan`, `seam_table`,
`smf`), `tests/fixtures/r8` 2 (`mg1074`) and `tests/fixtures/round5` 6 (`mg620`, `pre-repair`). Readers of these
paths: test CMake and test code under `tests/` (most of them), `tools/evidence` (34 lines), `scripts/experiments`
(8 lines), live and dated docs under docs/lab (44 lines), gated spec folders, the ledger's recorded evidence and
`tests/fixtures/pins-manifest.json` (110 lines). `tests/fixtures/r6` is the frozen MG-659 experiment input set: its
own `manifest.json` pins every file by hash, the registration file `docs/lab/round6/experiments-r6.md` and both
deviation logs name it, and frozen experiment entries read it.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Is `tests/fixtures/r6` moved? → A: No. It is pinned: a registration path names it, its `manifest.json` hashes
  every file (its README included) and frozen experiment entries read it by path. Nothing inside it is edited or
  added; it gets an allow-list row (reason `registration path`) and its pointer lives outside it, in the fixture index
  `tests/fixtures/README.md`.
- Q: What counts as "pinned" for a sub-folder of r7, r8 or round5? → A: A folder is pinned when any file in it is
  named, by path, in a registration path (read from mg_ledger, never edited), in a tracked `*frozen.json`, in a hash
  list that records the path together with the hash (for example `sealed.sha256`), or in a gated spec folder's
  recorded evidence that a later check re-reads by path. A path mentioned only in prose (a dated doc or a gated spec's
  text) does not pin; the path map resolves it.
- Q: Where is the old -> new map kept? → A: In the shared append-only map
  `docs/lab/history-words/engineering-path-map.tsv` (columns `old_path new_path feature`), as MG-1186 defined: one
  row per moved folder, plus one row per moved file, rows never edited or removed.
- Q: Purpose names? → A: Under `tests/fixtures/` by what the files are for, following MG-1035's fixture layout where
  a name fits (for example `r7/smf` to a standard-MIDI-file fixtures folder, `r7/plan` to plan fixtures); the plan's
  research table fixes every name and refuses a collision with an existing folder.

- Q: What happens when only some files of a sub-folder are pinned? → A: The whole sub-folder is classed `pinned` and
  stays (no folder is split between an old and a new place); the plan records which file pins it.
- Q: Does an empty stub folder or a redirect file stay at each moved old path? → A: No. The shared path map is the
  only pointer for moved folders, so no round-named path is left behind; pointers exist only in pinned folders.
- Q: What before and after evidence is kept? → A: In this spec folder's `evidence/`: the `ctest -N` lists, the content
  hash lists of moved and pinned files, and the inventory `--summary` output, each taken before and after (as MG-1186).
- Q: How are the moves committed? → A: One move-only commit per old top folder (`r7`, `r8`, `round5`) and one for
  the eight sibling entries together, with no content edits, then one commit for reader updates, so git rename detection keeps each file's history.

## User Scenarios & Testing *(mandatory)*

The users are engineers reading `tests/fixtures/` (who should see what a fixture is for, not which round added it),
the gate (which must run exactly the same tests on byte-identical fixture data) and anyone checking a recorded hash.

### User Story 1 - Purpose names for unpinned fixture folders (Priority: P1)

Every unpinned sub-folder of `tests/fixtures/r7`, `tests/fixtures/r8` and `tests/fixtures/round5` moves to a purpose
name, and every live reader points at the new path.

**Why this priority**: these folders hold most of the round-named fixture paths and the most reader lines.

**Independent Test**: after the change, no unpinned tracked path under `tests/fixtures/` carries a round marker, the
test list is the same and each moved file's content hash is the same as before.

**Acceptance Scenarios**:

1. **Given** the moved tree, **When** the round-wording inventory runs, **Then** it reports 0 live path rows under
   `tests/fixtures/` and 0 live reader lines naming the old unpinned paths.
2. **Given** the trees before and after, **When** `ctest -N` lists the tests of a configured Release build, **Then**
   the counts are equal and the sorted name lists are identical.
3. **Given** the blob hash list of every moved file before and after (`git ls-tree -r`), **When** the two lists are
   compared by file content, **Then** every hash is present on both sides and none changed.

---

### User Story 2 - Pinned fixtures stay with a pointer (Priority: P1)

Pinned folders (at least `tests/fixtures/r6`) stay where they are, keep every byte their pins name, and carry a short
pointer saying why they keep the old name and where the plain-named fixtures live.

**Why this priority**: registered experiments and recorded hashes must keep resolving; a moved pinned file would break
the frozen record.

**Independent Test**: the registration-path list and every pinned file's hash are byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** `mg_ledger registration-unchanged --base <before>`, **When** it runs on the change, **Then** it passes.
2. **Given** each pinned folder, **When** a reader opens the fixture index `tests/fixtures/README.md`, **Then** a line
   names the folder and the reason it stays, and an allow-list row with that reason covers it.

---

### User Story 3 - Old paths still resolve for records (Priority: P2)

Dated docs, gated specs and the ledger still name the old paths. The shared path map lets anyone find the new folder;
recorded files are not rewritten.

**Why this priority**: evidence stays readable without editing it.

**Independent Test**: every moved old path appears exactly once in the map with an existing new path.

**Acceptance Scenarios**:

1. **Given** the map, **When** this feature's map check runs, **Then** each old path maps to exactly one tracked new
   path, and no new path is used twice.

### Edge Cases

- Eight more round-named entries sit directly under `tests/fixtures/` (39 files, listed in FR-001). The acceptance
  asks for 0 live matches in the area, so they are in scope too (plan research R1, found during planning).
- Five files under `tests/fixtures/r7/corpus` are named `holdout.json`: they are synthetic stand-in fixtures, not the
  sealed holdout. They are counted and moved by the tracked-file list (`git ls-files`) and never opened; a name filter
  that drops "holdout" lines must not be used to count this folder (it gives 217 instead of 222).
- `tests/fixtures/r6/holdout/` holds only the sealed-set hash file; it is pinned and is never opened, moved or
  searched (holdout paths are pruned from every walk).
- A fixture path is built in code from parts (for example a folder variable joined with `smf`): the plan's reader
  search covers the folder name parts, and the unchanged test list plus a passing targeted run proves no reader was
  missed.
- A pins-manifest rule names an old path: the rule's path is updated (it is a live file), the hash values it guards are
  not changed.
- A golden or expected-output file contains an old fixture path as data: if the file is pinned by hash it stays and the
  folder it names stays pinned; otherwise the path inside it is updated and any test comparing it still passes.
- A test name carries a round marker: test names are not renamed here (MG-1165 owns them).
- A purpose name collides with an existing folder or with an MG-1035 name for different content: refused, the plan
  picks another.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan MUST classify every sub-folder of the four folders, and each of the eight other round-named
  entries directly under `tests/fixtures/` (`r6_adherence`, `r6_campaign_guard.json`, `r6_decompile_overlap`,
  `r6_export`, `r6_registry_report`, `r6_screen`, `r6_style_bands`, `round5_journeys`; 39 files), as `pinned` or `move` by the pin rule of the
  Clarifications and write the result as a table (folder, class, reason, new name) in its research file;
  `tests/fixtures/r6` MUST be `pinned`.
- **FR-002**: Every `move` folder MUST be moved with a history-preserving move (`git mv`) to its purpose name under
  `tests/fixtures/`; file contents MUST stay byte-identical (a file that holds an old path or a round word as data keeps
  it; FR-009 says how those lines are counted).
- **FR-003**: A live reader is a tracked file that a build, test, tool or script reads, or a living doc a person keeps
  current; a mention in the ledger, a gate manifest, a gated spec folder, a dated record or a research-owned doc is a
  recorded mention, not a reader. Every live reader of a moved path MUST point at the new path: test CMake and code under `tests/`, live
  tools (`tools/evidence`, `tools/repo_check`), live scripts, live engineering docs and the path rules of
  `tests/fixtures/pins-manifest.json`. Dated docs/lab records, research-owned docs, the ledger, gate manifests and
  gated spec folders MUST NOT be edited.
- **FR-004**: Each `pinned` folder MUST stay in place with no file inside it edited, added or removed, and MUST be
  named in the fixture index `tests/fixtures/README.md` (one line each: folder, why it keeps its name, where the
  plain-named fixtures are) plus an allow-list row in `docs/lab/history-words/engineering-allow-list.tsv` (kind
  `folder`, reason `registration` for `tests/fixtures/r6`; another pinned folder takes the matching reason from
  MG-1184's published reason list).
- **FR-005**: The set of registered CTest names MUST be unchanged: `ctest --preset windows-msvc-release -N` on a
  configured Release build, test-name lines only, sorted; count old = new and the lists identical.
- **FR-006**: The git blob hash of every moved file MUST be unchanged: each old path's hash before equals its new
  path's hash after, matched through the path map; every pinned file's hash MUST be unchanged at the same path.
- **FR-007**: The change MUST append one row per moved folder and one per moved file to
  `docs/lab/history-words/engineering-path-map.tsv`; rows are never edited or removed.
- **FR-008**: The 23 registration paths MUST be unchanged (`mg_ledger registration-unchanged` passes) and
  `mg_ledger validate` MUST give the same result as before.
- **FR-009**: After the change the inventory MUST report 0 live path rows under `tests/fixtures/` outside allow-listed
  pinned folders and 0 live reader lines naming an old moved path. Round words inside the content of moved fixture
  files stay byte-identical (FR-006): they are listed in `evidence/content-matches.txt`, stay counted by the ratchet
  and are reported as a follow-up (reversible lead decision: the drafted "= 0 in its area" is met for paths and
  readers; content lines need a hash-changing fixture edit, which is out of scope). The ratchet values of the touched
  areas MUST be lowered to the counts measured after the change (`--lower-ratchet`).
- **FR-010**: The targeted tests of every area with a changed reader MUST pass before merge (cycle-time rule 2).

- **FR-011**: A sub-folder with any pinned file MUST stay whole (class `pinned`); no empty folder or redirect file
  MUST remain at a moved old path.
- **FR-012**: Before and after evidence MUST be kept in this spec folder's `evidence/`: `ctest-before.txt` and
  `ctest-after.txt` (sorted test names), `hashes-before.tsv` and `hashes-after.tsv` (path and blob hash),
  `summary-before.txt` and `summary-after.txt` (inventory `--summary`) and `content-matches.txt` (FR-009); the before
  files are taken before the first move commit and the after files after the reader commit; and the moves MUST be committed move-only, one commit per old top folder (`r7`, `r8`, `round5`) and one for the eight sibling
  entries together, before the reader
  edits.

### Key Entities

- **Fixture folder row**: folder, class (`pinned` or `move`), reason, new name.
- **Path map row**: old path, new path, feature id (shared append-only file).

## Success Criteria *(mandatory)*

- **SC-001**: 0 unpinned fixture paths under `tests/fixtures/` carry a round marker after the change (inventory path
  rows).
- **SC-002**: Test count and names identical before and after (difference 0).
- **SC-003**: 0 changed hashes among moved and pinned fixture files.
- **SC-004**: 100% of moved old paths resolve through the map.
- **SC-005**: 0 bytes changed in registration paths, the ledger, gated spec folders and dated records.

## Assumptions

- MG-1184's inventory, word lists and shared allow-list and MG-1185's check and ratchet are merged before
  implementation; MG-1035's fixture layout names are used where one fits.
- The gate's `ctest -N` comparison uses the Release preset; Linux and macOS register the same file set.
- Research's docs/lab mentions are resolved by the map and by research's own RP-235 work, not edited here.
- Holdout paths are pruned from every search and walk this feature runs.
