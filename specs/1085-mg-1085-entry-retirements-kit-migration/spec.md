# Feature Specification: Entry retirements, kit-operation migration and the recovery invariant

**Feature Branch**: `specs/r8-next` (spec folder `specs/1085-mg-1085-entry-retirements-kit-migration`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1085 (Round 8, handle F31-C, acceptance R8F31-AC06 plus the retirements; start X06). Allocation row:
"entry retirements and kit-op migration of the 6 kit-op entries; recovery". Predecessors MG-1016 (invariant-only
tests), MG-1046 (kit dev corpus and promotion), MG-1082 (Python census and thin wrappers). Shared-file order S8
(entry catalog, `tools/evidence/entries`, `scripts/experiments/eNN`, `frozen.json`/`evidence_registry.json` rows):
MG-1015 -> MG-1016 -> MG-1050 -> MG-1082 -> MG-1085 (last writer). Planning note
`docs/lab/engineering/rounds/round8/planning/F31-hybrid-experiment-disposition.md` §3-4; the crosswalk of MG-1015
(`tests/evidence/entries/crosswalk/entries.tsv`, check `evidence.r8_crosswalk`, retirement query) is the input.

Measured on `2aff5be49` (read-only): 42 registered entries, each in up to three places: `scripts/experiments/eNN/`
(Python step list), `tools/evidence/entries/eNN.cpp` (native analysis), and old or equivalence harnesses
(`tests/r6/eNN/`, `tests/evidence/entries/*`). Crosswalk defaults (research approves each row): 6 kit-operation
(E03, E07, E26, E32, E59, E65), 18 invariant-tests, 15 retire (E02, E09, E10, E11, E13, E29, E31, E39, E43, E44,
E46, E56, E57, E58, E63; E43 and E63 sealed and never run), 3 research-decides (E47, E48, E50).

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the retirement record kept and what checks it? → A: `tests/evidence/entries/crosswalk/retired.tsv`
  beside MG-1015's crosswalk, checked by CTest `evidence.r8_retired_history` (with a planted self-test
  `evidence.r8_retired_history_selftest`); when Git history is unavailable (no Git, not a work tree, shallow clone) the
  history part reports "not verified", as MG-1015's check does, never a pass with missing data.
- Q: May a retired entry's file be removed when it is a registration path (repath.cpp's list or a path a tracked
  frozen.json names)? → A: No. Such a file stays in place, marked retired in the record (not run, not registered as a
  test); `mg_ledger registration-unchanged --base <before>` must pass. Removing registration paths needs its own
  owner-approved amendment after X06 (conservative default; repath.cpp is never edited).
- Q: What is the parity reference for a migrated kit operation? → A: The entry's Round 7 equivalence record values
  (`docs/lab/engineering/rounds/round7/equivalence/eNN.md`, or its new path through MG-1195's path map), copied by hand
  into the operation's test fixture with the source path and commit cited; the product never computes the expected
  values.
- Q: Which process does the recovery test kill? → A: `mg_evidence kit run` on a planted two-request operation against
  a loopback stand-in provider, killed at the journal pause hooks of MG-1044 (after send before record, after record
  before terminal line), then `kit recover` and a rerun; the uncertain request is marked, never resent automatically.
- Q: What happens to `evidence_registry.json` rows of retired ids? → A: The row stays (it is read by registration
  hashing) and gains nothing; the retired state lives in `retired.tsv`, and the registry readers join it (FR-004).

## User Scenarios & Testing *(mandatory)*

The users are research (who approves each disposition and later reads history), engineers who maintain the evidence
tool and the experiment kit, and reviewers who must still be able to check any recorded result.

### User Story 1 - Approved entries retire with their history reachable (Priority: P1)

Each entry whose crosswalk row is `retire` and `approved` is removed from the live tree (step list, entry-only native
analysis, entry-only harnesses), and its history stays reachable: the crosswalk row names the historical commit, the
frozen sha256 and the manifest and artifact references, and those resolve.

**Why this priority**: it is the retirement the round planned; dead entries cost build time and confuse readers.

**Independent Test**: for every retired id, the retirement query allows it, the live files are gone, and the
historical commit still holds the removed bytes with the recorded sha256.

**Acceptance Scenarios**:

1. **Given** an approved `retire` row, **When** retirement runs, **Then** the entry's step list folder, its entry-only
   native analysis and its entry-only harnesses are removed (registration paths and shared files excepted, FR-002), and the crosswalk row's historical commit holds each
   removed file whose sha256 equals the recorded one.
2. **Given** a row that is not approved, not `retire`, or whose commit does not resolve, **When** retirement is
   asked, **Then** nothing is removed and the query's named reason is reported.
3. **Given** E43 or E63 (sealed, never run), **When** they retire, **Then** no holdout path is read, listed or opened.

---

### User Story 2 - Kit-operation entries become kit operations (Priority: P1)

The six `kit-operation` entries are re-expressed as registered operations of the experiment kit, so a new corpus or
study can use their behaviour without the entry machinery; unchanged methods prove parity with the entry on dev,
synthetic and planted inputs, and changed methods are named redesigns.

**Why this priority**: it keeps the behaviour Round 8 needs while the entry form retires.

**Independent Test**: each migrated operation is listed by the kit's operation registry and produces, on the entry's
dev or synthetic fixture, the same result as the entry's recorded equivalence output (or a redesign note says why
not).

**Acceptance Scenarios**:

1. **Given** a migrated operation, **When** the kit lists its operations, **Then** it appears with a version and
   the source entry id.
2. **Given** the entry's dev or synthetic fixture, **When** the operation runs offline, **Then** its result equals
   the entry's recorded result, or the row names a redesign with research approval.
3. **Given** a planted wrong input, **When** the operation runs, **Then** it refuses with a named reason.

---

### User Story 3 - Recovery invariant kept (Priority: P1)

The E08 invariant (a run killed mid-way restarts without sending any request twice) survives as a native test that
kills a real process on a planted run and checks that the resumed run sends nothing already sent.

**Why this priority**: R8F31-AC06; it protects the no-resend rule of CLAUDE.md.

**Independent Test**: the recovery test passes; a planted mutant that resends after restart makes it fail.

**Acceptance Scenarios**:

1. **Given** a planted offline run with a stand-in loopback provider, **When** the process is killed after the k-th
   request and restarted, **Then** the stand-in has received each request exactly once and the run completes.
2. **Given** a mutant that resends the last uncertain request, **When** the test runs, **Then** it fails and names
   the duplicate.

### Edge Cases

- A retired id whose step-list file is a registration path: the file stays in place marked retired (Clarifications).
- A `research-decides` row (E47, E48, E50) still undecided at implement: not touched; the feature records it as
  waiting.
- An `invariant-tests` row: not retired here unless research changes it to `retire`; its live files stay with the
  MG-1016 tests.
- A support unit shared by a retired entry and a kept one (for example `m3common`, `m4common`): kept while any kept
  entry or operation links it.
- A harness shared by several entries: removed only when every entry using it is retired.
- `frozen.json` and the out-repo manifests are frozen records: never edited or deleted; retirement is recorded
  beside them, not in them.
- Registry readers (`tools/evidence/experiments.cpp` parses headings and hashes the scripts tree): updated in the same
  change so a retired id is reported as retired, never as missing.
- Holdout paths and `MidiGenesis-out` run folders: never read, listed or changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Retirement MUST act only on ids for which MG-1015's retirement query allows retirement (row exists,
  disposition `retire`, approval `approved` with reviewer and date, historical commit resolves); every other id is
  left unchanged.
- **FR-002**: For each retired id the change MUST remove its step-list folder, its entry-only native analysis, its
  entry-only harnesses and its test registrations, and MUST keep any file still used by a kept entry or operation and
  any registration path (repath.cpp's list or a path a tracked frozen.json names), which stays marked retired;
  `mg_ledger registration-unchanged --base <before>` MUST pass.
- **FR-003**: A retirement record (`tests/evidence/entries/crosswalk/retired.tsv`, checked by
  `evidence.r8_retired_history` and its planted self-test) MUST list per retired id: removed paths, the sha256 of each removed file, the
  historical commit, and the frozen sha256 from `frozen.json`; a check MUST verify each removed path exists at the
  historical commit with the recorded sha256, reporting "not verified" when Git history is unavailable.
- **FR-004**: The registry readers MUST report a retired id as `retired` with its commit (never as missing), and the
  entry-registration hashing MUST stay correct for the kept entries.
- **FR-005**: Each of the six `kit-operation` entries MUST be registered as a versioned operation in the kit's operation
  registry with its source entry id (`entry_e03_adherence/1`, `entry_e07_export_roundtrip/1`,
  `entry_e26_bundle_census/1`, `entry_e32_near_duplicate/1`, `entry_e59_trivial_controls/1`,
  `entry_e65_genre_adherence/1`), and its entry form retired under FR-001..FR-003 once the operation passes
  FR-006.
- **FR-006**: Each migrated operation MUST have a parity test on dev, synthetic or planted inputs against the entry's
  Round 7 equivalence record values (copied by hand into the fixture with source path and commit), or a redesign note approved by research; each MUST have a planted negative that it
  refuses.
- **FR-007**: A recovery test MUST kill a real `mg_evidence kit run` process at each journal pause point on a planted
  offline run with a loopback stand-in provider, run `kit recover`, restart it, and prove each request reached the stand-in exactly once (R8F31-AC06); a mutation that
  resends MUST be shown to fail it once (mutant not committed).
- **FR-008**: `frozen.json`, the out-repo manifests, recorded evidence, gated spec folders, `.autonomy/`,
  `tools/ledger/repath.cpp` and holdout paths MUST NOT be edited, deleted, read or walked by this feature.
- **FR-009**: No registered run, provider call, `real_validation` run or read of `out/` happens; all tests are offline
  and use dev, synthetic or planted inputs only.
- **FR-010**: The crosswalk check (`evidence.r8_crosswalk`) MUST still pass after the change, with each retired row
  naming MG-1085 as its successor.

### Key Entities

- **Retirement row**: entry id, removed path, sha256, historical commit, frozen sha256.
- **Migrated operation**: operation id and version, source entry id, parity test, redesign note (optional).
- **Recovery run**: planted run id, kill point, request ids sent, request ids received by the stand-in.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of approved `retire` rows retired; 0 files removed for any other row.
- **SC-002**: 100% of removed files found at the historical commit with the recorded sha256.
- **SC-003**: 6 of 6 kit-operation entries registered as operations, each with a passing parity test or approved
  redesign and a failing planted negative.
- **SC-004**: Recovery test: 0 duplicate requests after a kill and restart; the resend mutant fails.
- **SC-005**: 0 frozen records, evidence or holdout paths touched.

## Assumptions

- Start X06: the runs of record are closed; the entries' live files are no longer run inputs.
- MG-1015's crosswalk and retirement query, MG-1016's invariant tests, MG-1043/MG-1046's kit registry and promotion,
  and MG-1082's census have passed.
- Research has approved every row it wants retired before implement; an unapproved row simply stays.
