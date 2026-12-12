# Feature Specification: MG-1035 Minimal native fixtures replacing the recorded entry archives (F25)

**Feature Branch**: `round8/mg-1033-1035-testlayout`

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1035 (folder specs/1035-mg-1035-minimal-c-fixtures-replacing-23). F25 Minimal C++ fixtures replacing the 23 recorded.tar.gz (5.58 MB). Acceptance R8F25-AC01..AC06 (historical source reachable by named commit and hash; minimal native case keeps the hand expected assertion and a planted mutant fails; failure/crash/not_estimable cases keep status and cleanup; every mutation group of an entry retained before prune; cost measured; prune only at X06). Archives are frozen-run inputs: never delete or alter them; replacement fixtures are new files; an archive is retired only via a recorded mapping proven equivalent on dev/synthetic inputs; archives named by registration/deviation/pinned docs stay listed open. Predecessor MG-1033."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` "#### MG-1035"; acceptance R8F25-AC01..AC06 in
`round8-master-plan.md` section 6 (F25 acceptance references). Group G8, wave 2; predecessor MG-1033 (test layout moves).

## Context

The 23 fixture-fed entry tests (MG-976..982) read recorded inputs that the repack commit `906c105f8` packed into one
archive per entry, `tests/r6/eNN/recorded.tar.gz` (23 archives, 5,577,428 bytes in all, listed with sha256, size and
file count in `tests/r6/recorded-archives.json`). Configure checks each archive and extracts it into the build tree;
the entry test checks every extracted file against the plain `tests/r6/eNN/recorded/manifest.json`.

F25 replaces these binary captures with small fixtures that a native program writes at test time, one entry at a time.
The archives are frozen-run inputs: they are named by `tests/fixtures/pins-manifest.json` (glob
`tests/r6/*/recorded/*`), by `tests/governance/dispositions.json`, by the archive registry and by ledger and plan text.
This feature therefore never deletes, moves or edits an archive. It adds the proof that each archive's exact source is
reachable in history, a first native replacement (pilot entry E07) proven equivalent on the recorded dev inputs, the
failure, mutation and cost evidence for it, and an open list for the other 22 entries and for the prune, which happens
only at X06.

## Clarifications

### Session 2026-12-10

- Q: Which entry is the pilot for the native replacement? → A: E07 (the smallest archive: 4,470 bytes, 25 files, one
  normal test and one dry-run test, eight recorded mutation cases in two groups of cases); the other 22 entries stay
  open with their archive and reason (recommended option, reversible lead-agent default).
- Q: What counts as "equivalent on dev/synthetic inputs" for the pilot? → A: the natively written folder holds, for
  every file the entry's manifest lists, a file with the same path and the same sha256, and the unchanged entry test
  (same program, same hand-written expected values) passes on it; equivalence is byte identity of the inputs plus the
  same verdict, not a looser semantic match.
- Q: Is the archive retired by this feature? → A: No. The retirement mapping (archive -> native fixture, proof, test)
  is recorded as `proposed`; the archive and its registry row, extraction and pins stay until the X06 closeout
  (R8F25-AC06 open).
- Q: What does the history check do in a clone without full history? → A: it reports the test as skipped with the
  reason "history not available" (CTest skip, never a pass); CI checkouts use full history, so the check runs there.
- Q: Where may the native fixture writer put its output? → A: only below the build tree folder given to it, which it
  creates fresh; on any failure it removes what it wrote and exits non-zero.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prove every archive's source is reachable before anything is retired (Priority: P1)

A maintainer about to retire a recorded archive needs proof that the exact archive bytes and the unpacked files it was
made from are still reachable in history by a named commit, so that retiring the working copy never loses a frozen
input.

**Why this priority**: R8F25-AC01 is the precondition for every later prune; without it no archive may go.

**Independent Test**: run `governance.r8_recorded_history`; it reads the archive registry and checks each archive in
history.

**Acceptance Scenarios**:

1. **Given** the 23 registry rows and the repack commit `906c105f8`, **When** the history check runs, **Then** for each
   entry the archive blob at that commit has the registry's sha256 and byte count, and the commit's parent holds the
   entry's unpacked `recorded/` folder with the archive's file paths and the same manifest, and the check prints
   `recorded history: OK 23 archives`.
2. **Given** a planted registry row whose archive is not in history (self-test), **When** the check runs, **Then** it
   fails naming the entry and `MISSING` (deletion stays blocked).
3. **Given** a planted row whose sha256 differs from the history blob, **When** the check runs, **Then** it fails with
   `HASH` and the entry.

### User Story 2 - Run the pilot entry on natively written fixtures with its hand-written assertions (Priority: P1)

A maintainer wants E07's recorded inputs written by a small native program instead of extracted from a binary archive,
with the E07 test unchanged, so that the test keeps every hand-written expected value and a planted change to the
inputs is caught by those values.

**Why this priority**: R8F25-AC02 and AC04 are the substance of F25; the pilot shows the method on one entry.

**Independent Test**: `research.r8_e07_native` writes the fixture folder and runs the unchanged E07 program on it;
`research.r8_e07_native_mutant` writes a planted mutant and expects the E07 program to fail.

**Acceptance Scenarios**:

1. **Given** the native writer, **When** it writes the E07 folder, **Then** every file listed in
   `tests/r6/e07/recorded/manifest.json` exists with the listed sha256, no unlisted file exists, and the E07 test passes
   on that folder with `r6_e07: OK`.
2. **Given** the planted mutant `lost-note` (the reply of the `lost-reported` case no longer loses a note, with the
   manifest updated so the hash check passes), **When** the E07 program runs on it, **Then** it fails on a hand-written
   behaviour check (a `FAIL E07-` line), not on the hash check.
3. **Given** the eight recorded E07 mutation cases (groups `e07-base`, `settings`, `identical`, `planted`, `recorded`,
   `e07-dry-base`, `dry`), **When** the mutation report is built, **Then** every case name each group uses
   (`--case-alias` sources and targets) exists in the natively written folder, and a group whose case is missing makes
   the report fail (prune blocked).

### User Story 3 - Faults in fixture writing never turn into a pass (Priority: P2)

A maintainer needs a crash or partial write of the native fixtures, and a not_estimable case, to keep their status and
leave no stale folder that a later run could read as valid input.

**Why this priority**: R8F25-AC03; an accidental green on a half-written fixture would hide a lost input.

**Independent Test**: `governance.r8_native_fixture_faults` drives the writer with planted faults.

**Acceptance Scenarios**:

1. **Given** a planted fault after three files, **When** the writer runs, **Then** it exits non-zero and the output
   folder does not exist afterwards.
2. **Given** a natively written E07 folder with one listed file removed, **When** the E07 program runs on it, **Then**
   it fails (no accidental success).
3. **Given** the E07 `snapshot-crash` and absent-source cases, **When** the E07 program runs on the native folder,
   **Then** their recorded statuses (crash excluded and listed with an incomplete census, E07-227; `not_estimable` with the missing sources, E07-240) are asserted exactly
   as on the extracted archive.

### User Story 4 - Know the real cost before choosing to convert more entries (Priority: P3)

A maintainer deciding whether to convert the other 22 entries needs measured time and disk of archive extraction
versus native writing for the same preset, including the honest result when the native form is not smaller.

**Why this priority**: R8F25-AC05; the decision on the remaining entries rests on measured numbers.

**Independent Test**: the cost samples file under the feature's evidence folder.

**Acceptance Scenarios**:

1. **Given** the agent Release preset, **When** E07 is prepared five times each way, **Then** the evidence records each
   sample's wall time, the bytes on disk and in source for both forms, and the test verdicts of both runs.

### Edge Cases

- A registry row names an entry with no folder in the repack commit's parent: `MISSING` (US1).
- A history blob exists but its size differs from the registry: `HASH` names size and hash.
- The manifest lists a file the native writer does not write, or the writer writes an unlisted file: the native run
  fails before the E07 program starts (equivalence check).
- The output folder already exists: the writer removes it first, so no file from an earlier run survives.
- Windows line endings: the writer writes bytes exactly (binary mode); the check compares sha256, never text.
- Another entry's recorded files read by E07 (via `srcFile`): E07 reads none; the pilot records this and the check fails
  if E07 ever asks for a file outside its own folder in the native run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The history check MUST verify, for each of the 23 rows of `tests/r6/recorded-archives.json`, that the
  archive at the named repack commit has the row's sha256 and byte count, that the commit's parent holds the entry's
  unpacked `recorded/` folder with exactly the file paths the archive holds (plus `manifest.json`), and that the
  parent's `manifest.json` is the same object as the tracked one, so the per-file sha256 the entry tests check also
  binds the parent's files (R8F25-AC01).
- **FR-002**: The history check MUST fail naming the entry on any unreachable or mismatching source (`MISSING` archive
  or parent folder absent, `HASH` sha256 or size differs, `PATHS` path sets differ, `MANIFEST` manifest object differs), and MUST report a skip (never a pass) when the repository has no full history.
- **FR-003**: A native fixture writer for E07 MUST write, into a fresh folder below the build tree, exactly the files
  listed in `tests/r6/e07/recorded/manifest.json` (plus that manifest) with the listed sha256 (R8F25-AC02).
- **FR-004**: The E07 test program and its hand-written expected values MUST stay unchanged; the native run MUST use
  the existing `--recorded <folder>` option only.
- **FR-005**: A planted mutant of the native fixtures MUST make the E07 program fail on a behaviour check (`FAIL E07-`),
  with the mutant's manifest consistent so the hash check alone does not catch it.
- **FR-006**: The writer MUST exit non-zero and remove its output folder on any write failure, including a planted
  fault after N files; the E07 program MUST fail on a native folder missing a listed file (R8F25-AC03).
- **FR-007**: A mutation report MUST map every recorded E07 mutation case (from MG-978's
  `test_e07.mutation-cases.txt`) to the case files it needs and fail when any is absent from the native folder
  (R8F25-AC04).
- **FR-008**: The feature MUST record measured cost samples (wall time and bytes, five per form) for archive
  extraction and native writing of E07, with both verdicts (R8F25-AC05).
- **FR-009**: The feature MUST NOT delete, move or edit any archive, registry row, extraction rule, manifest, pin,
  disposition or frozen record. The only manifest change allowed is classifying the feature's own new files: two
  appended `tests/fixtures/pins-manifest.json` rules (class `input`) and their regenerated file rows, with every
  existing rule and row unchanged. The retirement mapping is recorded with status `proposed` and the prune stays open until
  X06 (R8F25-AC06).
- **FR-010**: The feature MUST list each of the other 22 entries as open with its archive size, file count and the
  reason (not converted in this pilot; archive pinned by `tests/fixtures/pins-manifest.json`).
- **FR-011**: Every new check MUST be judged by its exit code and register under the `governance` or `research` label
  through the group's batch file; any folder walk MUST prune `.git`, `.claude`, `build`, `node_modules`, the root
  `out` and `r6-holdout*` before descending.

### Acceptance, test and evidence map

| AC | Requirements | Tests | Evidence (`evidence/`) |
|----|--------------|-------|------------------------|
| R8F25-AC01 | FR-001, FR-002 | `governance.r8_recorded_history`, `governance.r8_recorded_history_selftest` | `history.txt` |
| R8F25-AC02 | FR-003, FR-004, FR-005 | `research.r8_e07_native`, `research.r8_e07_native_mutant` | `native-run.txt`, `mutant.txt`, `retirement-mapping.tsv` |
| R8F25-AC03 | FR-006 | `governance.r8_native_fixture_faults` | `faults.txt` |
| R8F25-AC04 | FR-007 | `governance.r8_e07_mutation_groups` | `mutation-groups.txt` |
| R8F25-AC05 | FR-008 | cost driver (manual evidence run, not a CTest) | `cost-samples.tsv` |
| R8F25-AC06 | FR-009, FR-010 | open until X06; changed-files proof | `retirement-mapping.tsv`, `open-entries.tsv`, `changed-files.txt` |

### Key Entities

- **Archive row**: entry, file, sha256, bytes, files (from the registry).
- **History proof**: entry, repack commit, archive blob sha256 and size, parent-commit file count, verdict.
- **Native fixture**: entry, folder, files written with sha256, writer version.
- **Retirement mapping**: entry, archive, native fixture, proof tests, status (`proposed` until X06), open reason.
- **Mutation group**: group name, case ids, case files needed, retained yes/no.
- **Cost sample**: form (archive or native), run number, wall time, bytes on disk, bytes in source, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 23 of 23 archives proven reachable with matching hash and size at the named commit, and their unpacked
  source present at its parent (`governance.r8_recorded_history`).
- **SC-002**: The E07 test passes on the natively written folder with 0 changed hand-written expected values and 0
  file hash differences against the manifest (`research.r8_e07_native`).
- **SC-003**: 1 planted behaviour mutant fails on a behaviour check (`research.r8_e07_native_mutant`); the self-test of
  the history check (`governance.r8_recorded_history_selftest`) catches 2 of 2 planted defects.
- **SC-004**: 3 of 3 planted faults end in a failure status with no output folder left or no accidental pass
  (`governance.r8_native_fixture_faults`).
- **SC-005**: 8 of 8 recorded E07 mutation cases have all their case files in the native folder
  (`governance.r8_e07_mutation_groups`).
- **SC-006**: 10 cost samples recorded (5 per form) with disk and source bytes for both forms.
- **SC-007**: 0 archives, registry rows, archive manifests, existing pins or frozen records changed by this feature
  (changed-files proof); the only additions to shared lists are the FR-009 pins-manifest rules and rows and one
  `tests/governance/r8/spec_readers.json` reader for the feature's own new files; 22 entries and the prune listed open.

## Assumptions

- The repack commit `906c105f8` and its parent are reachable in every full clone (CI uses `fetch-depth: 0`).
- The E07 recorded files are small enough (about 34 KB unpacked) to be written from the native program's own data;
  structural generation of the replies is out of scope for the pilot, so the source form may be larger than the archive
  (disclosed by FR-008).
- The mutation-case file of MG-978 (`specs/978-*/evidence/test_e07.mutation-cases.txt`) is read only.
- No provider, paid run, holdout or frozen run folder is touched; all inputs are dev/synthetic recorded fixtures.
