# Feature Specification: Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze (MG-652)

**Feature Branch**: `feat/mg-652-process-tooling` (spec directory `652-mg-652-process-tooling-pre-merge-freshness-ledger-lint`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-652 (R6-250) Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze. Why: theme T1 (Experiment harness and evidence flow); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: stale evidence and checklist second gates are caught before a merge, reopens carry reasons, and test registration and generated files stop producing merge conflicts."

**Round 6 context**: research proposal RP-167 (`docs/lab/eng-support/process-friction.md`, proposals P1, P2, P4 and P5;
P3, the source registers, is an engineering chore outside this feature). Predecessor R6-001 (MG-644, Round 6 tooling
bootstrap) may still be unmerged; this feature only needs the Round 6 plan entry, which is on main. A concurrent chore
(process speed-ups) adds a no-reopen guard and wording notes to the ledger tool; this feature coexists with both.

## Clarifications

### Session 2026-12-04

- Q: Does the feature touch the ledger itself? → A: No: it adds the lint and the bind-time field; the lead still writes ledger records (P2 of the preamble).
- Q: Are the source registers (RP-167 P3) part of this feature? → A: Out of scope; engineering does it as a chore.
- Q: Why must this feature run early in Round 6? → A: The per-area test lists change the file every later feature registers tests in, so they must exist before those features start.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refuse a merge that makes gated evidence stale or leaves checklist items open (Priority: P1)

Before the lead merges a feature branch, it runs one pre-merge check (`python -I scripts/premerge_check.py check`).
The check compares the spec, plan and checklist files of every recorded (pass) feature the branch touches with the
files at that feature's gated revision, and lists every checklist the branch changes that still holds an open item
(`- [ ]`). In Round 5 these two cases caused 23 second gates and one revert (`d119dc5bfe`); the check catches them
before the merge, in under 10 seconds. The slot-release step of the lead (`agent_slot.ps1 -Release`) runs the same
check, so it is part of the merge routine without a separate call.

**Why this priority**: second gates are the largest avoidable cost of Round 5 (median 10.4 h start-to-pass against
6.3 h for one-gate features).

**Independent Test**: `governance.r6_premerge_freshness` replays the historical branch state `d119dc5bfe^` and planted
branches in a private temporary repository.

**Acceptance Scenarios**:

1. **Given** the repository at `d119dc5bfe^` (the gated MG-202 spec edited after its gate), **When** the check runs on
   that state against the revision before the edit, **Then** it exits non-zero and names MG-202 and `spec.md` with the
   code `STALE`.
2. **Given** a planted branch that adds an open item `- [ ]` to a feature checklist, **When** the check runs, **Then** it
   exits non-zero and names the checklist file and its open-item count with the code `UNTICKED`.
3. **Given** a planted clean branch (code and test changes, all touched checklists ticked, no gated spec edited),
   **When** the check runs, **Then** it exits 0 and finishes in under 10 seconds.
4. **Given** a slot whose branch edits a gated spec, **When** the lead runs the slot release step, **Then** the release is
   refused with the check's findings and the slot stays on its branch.

---

### User Story 2 - Every reopen carries a reason and every start time is recorded (Priority: P1)

The lead runs `python -I scripts/ledger.py lint` after a ledger change. It compares the ledger with an earlier ledger
(a file or a git revision) and reports: a feature moved from pass to another state without a new notes entry
(`REOPEN-NO-REASON`), an attempts increase without a new gate run id (`ATTEMPT-NO-GATE`), a pass feature whose spec
directory changed after its gated revision (`FROZEN-DRIFT`), and a Round 6 feature that
left pending in the change without a start time (`NO-START`). Binding a feature (`python -I scripts/speckit_feature.py MG-XXX`) records the start time in the spec
directory, and the ledger tool copies it into the record the next time the lead writes that record.

**Why this priority**: Round 1-5 had 11 reopens, and only 2 of 643 features had a start time, so start-to-pass had to
be inferred from spec commits.

**Independent Test**: `governance.r6_ledger_lint` runs the lint on planted before/after ledgers and binds a planted
feature in a temporary tree.

**Acceptance Scenarios**:

1. **Given** a planted ledger pair where a pass feature became pending without a new note, **When** the lint runs,
   **Then** it exits non-zero and reports `REOPEN-NO-REASON` with the feature id.
2. **Given** the same pair where the reopen added a notes entry (for example the owner-reopen note the no-reopen guard
   writes), **When** the lint runs, **Then** it reports no finding for that feature and exits 0.
3. **Given** a planted pair where a feature's attempts rose without a gate run id in its checks, **When** the lint runs,
   **Then** it reports `ATTEMPT-NO-GATE`.
4. **Given** a newly bound feature, **When** its start record is read and the lead writes its record, **Then**
   `started_utc` is non-null and equals the bind time (not later overwritten by a second bind).
5. **Given** a started Round 6 feature with no start time anywhere, **When** the lint runs, **Then** it reports
   `NO-START`.

---

### User Story 3 - Gated specs stay frozen; amendments go into numbered files (Priority: P2)

After a feature's gate its spec directory stays byte-identical. Later amendments go into
`specs/<feature>/amendments/NNN.md` and are named in the feature's ledger notes. The rules are written in
`docs/lab/engineering/rounds/round6/process-rules.md`.

**Why this priority**: a changed gated spec silently makes its evidence stale (MG-342, MG-621, revert `d119dc5bfe`).

**Independent Test**: `governance.r6_spec_frozen_at_gate` runs the frozen-spec check on planted features in a private
temporary repository and on the repository itself.

**Acceptance Scenarios**:

1. **Given** a planted pass feature whose `spec.md` was edited after its gated revision, **When** the check runs, **Then**
   it exits non-zero with `FROZEN-DRIFT` naming the feature and the file.
2. **Given** a planted pass feature with a new `amendments/001.md` that its ledger notes name, **When** the check runs,
   **Then** it exits 0.
3. **Given** the same amendment file not named in the notes, **When** the check runs, **Then** it exits non-zero with
   `AMENDMENT-UNREFERENCED`.
4. **Given** the repository on main, **When** the check runs over Round 6 features (MG-644 and later), **Then** it exits 0.

---

### User Story 4 - Test registration and generated files stop producing merge conflicts (Priority: P2)

Tests are registered in per-area lists `tests/<area>/CMakeLists.txt` that the top-level `tests/CMakeLists.txt` only
includes, so two branches that add tests in different areas no longer edit the same lines. Generated files (the UX
inventory, feature evidence, owner review, golden fixtures) are never resolved by hand: a generated-files check
(`python -I scripts/generated_files.py check`) tells whether a committed generated file equals its regeneration, and the
pre-merge check prints a batch merge order (`premerge_check.py order`) that puts golden-touching branches last.

**Why this priority**: tests/CMakeLists.txt conflicted in 43 merges, the UX inventory in 27, golden fixtures in 10.

**Independent Test**: `governance.r6_test_lists_per_area`, `governance.r6_generated_files_regenerated` and
`governance.r6_merge_order`.

**Acceptance Scenarios**:

1. **Given** the test list before the split, **When** the split is done and the tree configured, **Then**
   `ctest --preset windows-msvc-release -N` lists exactly the same test names and the top-level tests/CMakeLists.txt
   holds no `add_test` line.
2. **Given** a per-area list file that exists but is not included, or an `add_test` line put back into the top-level
   file, **When** `governance.r6_test_lists_per_area` runs, **Then** it fails and names the file.
3. **Given** a copy of the UX inventory whose Markdown was edited by hand, **When** the generated-files check runs,
   **Then** it exits non-zero with `GENERATED-DRIFT`; **Given** the regenerated copy, **Then** it exits 0.
4. **Given** planted branches of which some touch golden fixtures, **When** `premerge_check.py order` runs, **Then**
   every golden-touching branch is listed after every other branch, and the input order is kept within each group.

### Edge Cases

- A feature in the ledger with state pass but no `source_revision` or no `spec_path`: skipped by the freshness and
  frozen checks and reported as `NO-REVISION` by the lint only when it is a Round 6 feature.
- A file missing at the gated revision but present on the branch (or the reverse) counts as changed.
- A spec edit accepted as wording by the concurrent wording-note rule (same requirement id set, note pins the current
  file hashes) is not reported as `STALE` or `FROZEN-DRIFT`.
- Historical drift of Round 1-5 features (spec directories created after their gate) is not enforced on main: the
  frozen check covers MG-644 and later by default; the freshness check covers only features the branch touches unless
  `--all` is given.
- A branch already merged into main (the slot release step runs after the merge): the check scopes to the slot's
  feature (derived from the branch name) and to every Round 6 pass feature, so it stays meaningful.
- Not a git repository, an unknown revision or an unreadable ledger: usage error, exit 2, never a pass.
- A second bind of the same feature keeps the first start time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `premerge_check.py check` MUST compare, for every pass feature in scope, the spec.md, plan.md and
  checklist files on the branch with those at the feature's `source_revision`, and report each difference as `STALE`.
- **FR-002**: The scope MUST be the pass features whose spec directory the branch changes relative to its merge base
  with the base revision, plus the feature named with `--feature`, plus every pass feature from MG-644 on; `--all`
  widens it to every pass feature.
- **FR-003**: `premerge_check.py check` MUST report every checklist file changed by the branch (and every checklist of
  the `--feature` feature) that still contains `- [ ]` as `UNTICKED` with the open-item count.
- **FR-004**: Every command of this feature (`premerge_check.py check|order|frozen`, `ledger.py lint`,
  `generated_files.py list|check`) MUST exit 0 with no finding, 1 with findings, 2 on a usage, unknown-revision,
  repository or unreadable-ledger error; `premerge_check.py check` MUST finish in under 10 seconds on this repository.
- **FR-005**: `agent_slot.ps1 -Release` MUST run the check for the slot's branch before releasing the slot and refuse the
  release on a non-zero exit; a `-Check` switch MUST run the same check without releasing.
- **FR-006**: `ledger.py lint` MUST report `REOPEN-NO-REASON` for a pass-to-non-pass transition without a new notes
  entry, `ATTEMPT-NO-GATE` for an attempts increase without a check `run_id` that the earlier ledger did not hold, `FROZEN-DRIFT` for a pass feature whose spec
  directory changed after its gated revision, and `NO-START` for a Round 6 feature that leaves pending between the two ledgers without a start time;
  exit 0/1/2 as in FR-004.
- **FR-007**: `ledger.py lint` MUST accept the earlier ledger as a file (`--before`) or a git revision (`--base`, default
  `HEAD`), and MUST coexist with the no-reopen guard of `ledger.py set` (an owner-reopen note counts as a reason).
- **FR-008**: `speckit_feature.py` MUST write the bind time as `started_utc` into a start record in the feature's spec
  directory on the first bind only, and `ledger.py` MUST copy it into the ledger record when the lead writes a record
  whose `started_utc` is null; agents never write the ledger.
- **FR-009**: The frozen-spec check MUST report `FROZEN-DRIFT` for any added, changed or removed file of a pass
  feature's spec directory after its gated revision, except files `amendments/NNN.md` (three digits) that the feature's
  notes name; an amendment not named MUST be reported as `AMENDMENT-UNREFERENCED`.
- **FR-010**: Every add_test registration MUST live in a per-area `tests/<area>/CMakeLists.txt` (or one of the existing
  `tests/*.cmake` topic files, which stay) included from the top-level tests/CMakeLists.txt, which holds no `add_test`
  line; the split MUST keep the set of test names listed by
  `ctest -N` in the Release configuration identical (0 missing, 0 added).
- **FR-011**: `governance.r6_test_lists_per_area` MUST fail when the top-level file has an `add_test` line, a per-area
  list exists but is not included, an included list is missing, or a test name of the recorded pre-split list is no
  longer registered in the Release configuration.
- **FR-012**: `generated_files.py check` MUST report `GENERATED-DRIFT` when a registered generated file differs from its
  regeneration (UX inventory Markdown rendered from its JSON by default; feature evidence and owner review with `--all`),
  and `generated_files.py list` MUST name every generated file kind (UX inventory Markdown and JSON, feature evidence,
  owner review, golden fixtures) with its regeneration command.
- **FR-013**: `premerge_check.py order BRANCH...` MUST print the batch merge order with every golden-touching branch
  (changes under tests/fixtures/ or to a file whose name contains `golden` or `.expected.`) after the others, keeping
  input order within each group, and name the golden files of each such branch.
- **FR-014**: `docs/lab/engineering/rounds/round6/process-rules.md` MUST state the pre-merge check, the lint, the
  start record, per-area test lists, generated-file regeneration, merge order and the spec freeze with amendments.
- **FR-015**: All tooling MUST be standard-library Python run with `python -I` (plus the PowerShell slot script and the
  CMake test lists), offline, with zero outbound connections, no credentials or personal data in fixtures, output or evidence, and no
  product source change; mg_core
  stays Qt-free.

### Key Entities

- **Pass feature record**: ledger record with `state`, `source_revision`, `spec_path`, `attempts`, `checks` (gate run
  ids), `notes`, `started_utc`.
- **Start record**: `started.json` in the spec directory, `{"id", "started_utc"}`, written once at bind.
- **Amendment**: `specs/<feature>/amendments/NNN.md`, named in the feature's notes.
- **Finding**: code (`STALE`, `UNTICKED`, `REOPEN-NO-REASON`, `ATTEMPT-NO-GATE`, `FROZEN-DRIFT`,
  `AMENDMENT-UNREFERENCED`, `NO-START`, `NO-REVISION`, `GENERATED-DRIFT`), feature id and path, one line each.
- **Per-area test list**: `tests/<area>/CMakeLists.txt`, included by the top-level tests/CMakeLists.txt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The historical replay `d119dc5bfe^` and a planted unticked checklist are refused (non-zero exit) and a
  clean branch passes, each in under 10 seconds.
- **SC-002**: 100% of planted reopens without a reason are reported and 0 reopens with a reason are reported.
- **SC-003**: The test name list before and after the split is identical (0 missing, 0 added) and the top-level test
  list has 0 add_test lines.
- **SC-004**: A hand-edited UX inventory is refused and the regenerated one accepted (2 of 2 planted cases).
- **SC-005**: In every planted batch, 100% of golden-touching branches are ordered after all others.
- **SC-006**: A planted gated-spec edit is refused and a referenced amendment accepted (2 of 2 cases); the six named
  tests pass in the Release suite.

## Assumptions

- The lead keeps writing ledger records; this feature changes no ledger record itself (Round 6 preamble P2).
- Exit codes follow the repository script convention (0 ok, 1 findings, 2 usage); this feature adds no studio CLI
  command, so the studio CLI exit-code table (R6-061) is unchanged; findings are reported as one line each
  (`<CODE> <id> <path>`), never as extra exit codes.
- Round 6 starts at MG-644; enforcement of the freeze on earlier rounds would flag historical drift that predates the
  rule and is therefore informational only (`--all`, `--from`).
- The source-register split (RP-167 P3) is out of scope.
- The feature is scheduled in the first Round 6 batch, before any feature that registers tests, so later features add
  their tests to a per-area list from the start.
- Cost: 0 USD; no provider, network or credential is involved.
