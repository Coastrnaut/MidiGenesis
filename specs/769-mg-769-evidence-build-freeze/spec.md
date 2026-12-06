# Feature Specification: Evidence build freeze

**Feature Branch**: `spec/mg-769-evidence-freeze` (Spec Kit specify..analyze only; implement runs later in a build slot)

**Created**: 2026-12-06

**Status**: Draft (pipelined Spec Kit, schedule rule 2: implement waits until MG-763, MG-767 and MG-768 are done)

**Input**: MG-769 (R6-230), theme T1 (Experiment harness and evidence flow); kind build; cost offline; paper reasons
C20-R1, C20-R4 (informs them; moves no claim reason).

## Why

Every registered Round 6 number must come from one recorded build, so results are comparable and no experiment runs
on a build that later features still change. Engine-changing features (for example CADENCE, energy and the studio
composite) would otherwise land between registered runs, and entries would measure different builds.

**Who**: experiment runners and agents scripting the studio CLI, and the engineering lead verifying evidence.

## Freeze preconditions

The freeze happens once, after all of the following hold. It is refused while any of them is open.

1. **Every ledger predecessor of MG-769** (the generated list, 97 ids at the time of writing) has passed and its gated
   revision is an ancestor of the freeze commit. The check reads the full list from the ledger, never a sample.
2. **The four later freeze preconditions of the 2026-12-06 amendment (Part A)** have passed and their gated
   revisions are ancestors of the freeze commit. The ledger validator cannot list these later ids as predecessors of
   MG-769 (validator order), so they are named here, in the freeze-preconditions record and in an explicit tasks.md
   freeze task that stays unticked until they pass:
   - **MG-890**: sep/1 voice separation in the realised-notes cadence checker (pending an owner-approved seam
     deviation).
   - **MG-891**: studio `analyze` and `snapshot` take `--engine-mode`, with a structured seams block.
   - **MG-894**: fix of the MG-653 Section ENERGY velocity-ramp defect (ENERGY had no effect through `studio export`).
   - **MG-895**: the studio composite equals the legacy MG-086 composite.
   If any of these ids is not yet in the ledger on main, the freeze treats it as open (not passed).
3. **Prompt-parser inputs** are decided: each of the two prompt-parser branches is `merged` or `excluded`, as
   recorded by MG-744 (R6-246) (at writing both are `merged`).
4. The freeze commit is main or an ancestor of main. It is built from a fresh detached worktree, so uncommitted edits
   in any checkout cannot enter the evidence binaries.

## Clarifications

### Session 2026-12-06

- Q: Why freeze? → A: Engine-changing features (for example R6-013 CADENCE, R6-015 energy, R6-200, R6-201, R6-224)
  would otherwise land between registered runs, so entries would measure different builds.
- Q: Match on binary sha256? → A: No. MSVC binaries embed paths and link timestamps, so the match is source commit,
  configuration (build type, /fp mode, Qt flag) and compiler version; the sha256 is recorded for information only.
- Q: Why a detached worktree and not a slot? → A: Slot builds serve feature development only; an evidence binary
  built in a slot could carry a slot's local state, so it is forbidden.
- Q: Who records it? → A: The feature agent, after every generated predecessor and the four later preconditions
  (MG-890, MG-891, MG-894, MG-895) have passed; the lead runs one gate on that commit.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline
  check.

Coverage scan (non-interactive, 2026-12-06): no further question asked. Scope, data, failure handling, privacy and
completion signals are clear; build duration and log handling are plan-level and go to plan.md Assumptions.

Reversible lead decisions taken by the specifying agent (never stop to ask; recorded here and in plan.md Assumptions):

- D1 Later preconditions: MG-890, MG-891, MG-894 and MG-895 are enforced three ways: named in this spec, listed in a
  committed freeze-preconditions record read by the freeze and by `governance.r6_evidence_build_after_products`, and
  an unticked tasks.md freeze task (so `mg_ledger set MG-769 pass` refuses an early freeze). A later amendment may add
  ids to the record before the freeze.
- D2 Before the freeze (no evidence-build record on main) the three governance checks run their planted self-tests
  and report the live part as `pre-freeze` without failing, so CI stays green while predecessors land; MG-769 cannot
  pass without the record (its evidence file and the freeze task need it).
- D3 Paths in the record are relative to the main checkout (`out/r6-evidence/<commit>`); no user home or machine path
  is committed.
- D5 Freeze commit timing: the ledger scope names "the main commit merged at Step 0". Under pipelined Spec Kit and
  the later preconditions, implement may start before the freeze may happen, so the freeze commit is the main commit
  merged right before the freeze (FR-012). The intent is unchanged: the feature's own commits change no build input.
- D4 The sealed holdout is never opened by this feature: only the committed hash file
  (tests/fixtures/r6/holdout/sealed.sha256) is hashed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One recorded evidence build (Priority: P1)

When every freeze precondition holds, an agent freezes: it builds the three named configurations once from a
detached worktree at the freeze commit into `out/r6-evidence/<commit>/{release,core-release,fp-fast-probe}` of the
main checkout and writes the evidence-build record (docs/lab/engineering/rounds/round6/evidence-build.json).

**Why this priority**: without the record no registered run can start.

**Independent Test**: `governance.r6_evidence_build_configurations` checks the record's fields for all three
configurations; the freeze command's refusal paths are exercised on planted roots.

**Acceptance Scenarios**:

1. **Given** all freeze preconditions hold, **When** the freeze runs, **Then** each configuration is configured and
   built once in a fresh tree from a detached worktree at the freeze commit (never in a slot), and the record lists,
   per configuration: preset, configure and build commands, extra flags, compile flags, compiler full version, build
   type, /fp mode, Qt flag, engine version string (each as the tree's `midigenesis --version --json` reports it), the
   CLIs built, the bin folder and the informational binary sha256 values; and once: the freeze commit, the bin-root
   path, the fixture-set hash, the sha256 of the sealed holdout hash file, the parser-input decisions and the
   predecessor and precondition ids checked with their gated revisions.
2. **Given** a predecessor or one of MG-890, MG-891, MG-894, MG-895 has not passed or its gated revision is not an
   ancestor of the freeze commit, **When** the freeze runs, **Then** it builds nothing, writes no record and states
   the refusal naming every open id.
3. **Given** the parser-inputs record shows a branch that is neither `merged` nor `excluded`, **When** the freeze
   runs, **Then** it refuses and names the branch.
4. **Given** the freeze runs, **When** it reads its inputs, **Then** it reads only the committed holdout hash file and
   never opens, lists or hashes anything in the sealed holdout folder or its backup.

---

### User Story 2 - Runs of record only on the recorded build (Priority: P1)

A registered experiment run takes `--bin-root out/r6-evidence/<commit>` and is accepted only when each tree's
`--version --json` matches the record.

**Why this priority**: the record is useless unless runs on other builds are refused.

**Independent Test**: `governance.r6_evidence_build_configurations` plants records against real CLI binaries.

**Acceptance Scenarios**:

1. **Given** a planted record whose source commit differs from the binaries' reported commit, **When** a registered
   run checks the bin-root, **Then** it is refused as `not_run: wrong_build`.
2. **Given** a rebuild of the recorded commit and configuration with the same compiler version whose binary sha256
   differs from the recorded value, **When** the check runs, **Then** it is accepted.
3. **Given** the record, **When** the configurations are checked, **Then** fp-fast-probe reports /fp:fast in its
   compile flags and `fast` as its /fp mode, and release and core-release do not (`precise`); release reports Qt and
   core-release does not; all three report the same compiler version.
4. **Given** a planted record whose source worktree or build tree lies outside its bin-root (for example in a slot
   folder), **When** the configurations check runs, **Then** it fails naming the configuration.

---

### User Story 3 - The freeze stays true (Priority: P1)

After the freeze, any change to a build input on main without a newer record is caught, and the record is checked
against the full predecessor list.

**Why this priority**: a build-changing merge after the freeze silently invalidates every registered result.

**Independent Test**: `governance.r6_evidence_build_record` and `governance.r6_evidence_build_after_products` on
planted git repositories and planted ledgers, then on the real tree.

**Acceptance Scenarios**:

1. **Given** a record and a later commit that changes a build input (src/, include/, cmake/, any CMakeLists.txt
   outside tests/, CMakePresets.json), **When** `governance.r6_evidence_build_record` runs, **Then** it fails naming
   the commit and the path.
2. **Given** later commits that change only docs, tests (including tests/**/CMakeLists.txt) or scripts/experiments,
   **When** the record check runs, **Then** it passes.
3. **Given** a newer record whose freeze commit follows the build-input change, **When** the record check runs,
   **Then** it passes.
4. **Given** a ledger where one predecessor of MG-769 (anywhere in the list, for example the 97th of 97) has a gated
   revision that is not an ancestor of the freeze commit, or no gated revision, **When**
   `governance.r6_evidence_build_after_products` runs, **Then** it fails naming that id.
5. **Given** the freeze-preconditions record lists MG-890 and that id is missing from the ledger or not passed,
   **When** the after-products check runs on a record, **Then** it fails naming MG-890.
6. **Given** no evidence-build record exists yet, **When** any of the three checks runs, **Then** the planted
   self-tests still run and the live part reports `pre-freeze` without failing.

### Edge Cases

- History unavailable (shallow clone) or freeze commit unknown to git: the record and after-products checks fail with
  a message naming the missing commit, never pass silently.
- A predecessor is `not_applicable` instead of `pass`: accepted only when it has no gated revision to check, and it is
  listed as such in the record.
- The build of one configuration fails: no record is written; earlier trees are left for diagnosis and the freeze is
  re-run from the start.
- `CXXFLAGS` already set in the environment: release and core-release are configured with it cleared; only
  fp-fast-probe sets it.
- A configuration folder or a listed CLI is missing under the bin-root: the runner refuses as `not_run: wrong_build`.
- A build-changing feature must merge after the freeze: it needs a new freeze and a rerun of every registered entry,
  recorded as a deviation; the new record names the one it supersedes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The freeze MUST refuse unless every ledger predecessor of MG-769 has passed (or is not applicable) with
  a gated revision that is an ancestor of the freeze commit; the full list is checked.
- **FR-002**: The freeze MUST refuse unless MG-890, MG-891, MG-894 and MG-895 (and any id later added to the
  freeze-preconditions record) have passed with gated revisions that are ancestors of the freeze commit.
- **FR-003**: The freeze MUST refuse while either prompt-parser branch is neither `merged` nor `excluded`, and MUST
  copy both decisions with their commits into the record.
- **FR-004**: The freeze MUST build each of the three named configurations once, in a fresh tree, from a detached
  worktree at the freeze commit, never in a feature slot; release and core-release with no extra flags, fp-fast-probe
  with /fp:fast added at its first configure.
- **FR-005**: The record MUST contain every field listed in User Story 1 scenario 1 for all three configurations.
- **FR-006**: Binary sha256 values MUST be recorded as informational and MUST NOT be used to accept or refuse a build.
- **FR-007**: A registered run on a bin-root whose CLIs report another source commit, configuration or compiler
  version than the record MUST be refused as `not_run: wrong_build`.
- **FR-008**: `governance.r6_evidence_build_record` MUST fail when a commit after the freeze commit changes a build
  input and no newer record exists, naming the commit and path.
- **FR-009**: `governance.r6_evidence_build_after_products` MUST check every predecessor in the ledger and every
  freeze-precondition id against the record's freeze commit.
- **FR-010**: `governance.r6_evidence_build_configurations` MUST check the fields, the /fp:fast split, the Qt split,
  one compiler version across configurations, and the runner's acceptance and refusal on planted records.
- **FR-011**: The feature MUST NOT open, list, read or hash anything in the sealed holdout folder or its backup; it
  records only the sha256 of the committed holdout hash file.
- **FR-012**: The feature's own commits MUST NOT change a build input. The freeze commit is the main commit merged
  into the feature branch right before the freeze, once every freeze precondition holds (with pipelined Spec Kit the
  tooling may be implemented earlier; an earlier main merge is not the freeze commit).
- **FR-013**: The freeze command MUST use the existing studio exit classes only (0 ok, 2 usage, 3 io, 5 validation);
  a refusal is a completed check that exits 0 and states its verdict in the JSON `outcome` field.
- **FR-014**: The freeze MUST be offline: zero outbound connections, no provider, no download.
- **FR-015**: Committed files MUST NOT contain machine-specific absolute paths; paths are relative to the main
  checkout.
- **FR-016**: The freeze MUST refuse a commit that is neither main nor an ancestor of main, and the record MUST name
  the detached worktree the configurations were built from (inside the bin-root, never a slot), so
  `governance.r6_evidence_build_configurations` can check where the build happened.

### Key Entities

- **Evidence-build record**: one JSON document for the current freeze: freeze commit (`source_commit`), bin-root,
  per-configuration provenance, input hashes, parser decisions, checked ids, superseded record.
- **Configuration**: release, core-release or fp-fast-probe; its preset, flags, reported version fields and CLIs.
- **Freeze-preconditions record**: the committed list of later ids (MG-890, MG-891, MG-894, MG-895) the freeze waits
  for besides the ledger predecessors.
- **Bin-root**: `out/r6-evidence/<commit>/` of the main checkout with one folder per configuration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The record lists 100% of the required fields for 3 of 3 configurations.
- **SC-002**: 100% of the ledger predecessors (97 at writing) and 4 of 4 later preconditions are checked against the
  freeze commit; a single planted open id anywhere in the list is reported.
- **SC-003**: 1 of 1 planted wrong-commit record is refused as `not_run: wrong_build`; 1 of 1 same-version rebuild
  with a different binary sha256 is accepted.
- **SC-004**: 1 of 1 planted build-input change after the freeze makes the record check fail; 0 false failures on
  docs-only and tests-only changes.
- **SC-005**: 0 accesses to the sealed holdout folder or its backup by the feature's code and tests.
- **SC-006**: `ctest --preset windows-msvc-release -R "^(governance\.r6_evidence_build_record|governance\.r6_evidence_build_after_products|governance\.r6_evidence_build_configurations)"`
  runs 3 tests and all pass.

## Assumptions

- The runner (MG-666) already reads the record's `source_commit` and per-configuration fields and refuses mismatches;
  this feature fills the record it reads and adds no new outcome.
- Reuse checks (R6-090, MG-826) match on the fields listed in the ledger scope and never on binary sha256; they are
  out of scope here.
- Mock and dry runs before the freeze are allowed and are not of record.
- A build-changing feature after the freeze needs a new freeze and a rerun of every registered entry, recorded as a
  deviation.
