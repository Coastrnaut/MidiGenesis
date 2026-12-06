# Feature Specification: E26 end-to-end autonomous rerun reproducibility

**Feature Branch**: `feat/mg-807-826-evidence-pack` (group branch: MG-822, MG-807, MG-825, MG-826)

**Created**: 2026-12-06

**Status**: Draft (pre-build only: see "Run hold")

**Input**: User description: "MG-825 (R6-087): E26 end-to-end autonomous rerun reproducibility. Question: Does a second
complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build reproduce the evidence
bundle's content byte for byte? The feature runs the preregistered entry E26 (docs/lab/round6/experiments-r6.md#e26,
entry sha256 `9e9e56eb0d65f73c322eda77ef2df08c8e96ea84e948507c00f06af0b8b68ea3`) unchanged and records its outcome."
Theme T16 (autonomous evidence pipeline); informs paper reasons C20-R1 and C20-R4 (C20-R3 listed by the entry); weight
check, no claim family, moves no claim reason. Scope and acceptance: ledger entry MG-825 and
docs/lab/round6/prompts.md#r6-087.

## Run hold

E26 runs after the R6-230 evidence build (MG-769) and after every other registered entry has a recorded result (the
ledger dependency list). Before that, this feature pre-builds only what needs no run of record: the comparison and
census of three evidence bundles, the positive-control stage and their test, all on planted bundles. The run of record
(two complete pipeline runs and a same-build repeat on the evidence build) waits for MG-769 and every listed entry.

## Clarifications

### Session 2026-12-06

Answers from docs/lab/round6/prompts.md#r6-087 (Q1-Q4), recorded without prompting.

- Q: Which entries does each arm run? -> A: Every registered entry with cost class offline (recorded data and offline engines); every other entry appears as `not_run` in each arm and must match as a record (FR-002).
- Q: Which fields are volatile? -> A: The list frozen in E26 (start and end UTC, durations, host name, absolute paths, process ids, sha256 of executables and build trees); they live in the bundle's environment part and are compared descriptively only (FR-005).
- Q: What is the positive control? -> A: A test-only planted stage that writes a random token; it must be reported as the only mismatch of its pair and is excluded from the release bundle (FR-006).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A byte-identity verdict for the regenerated evidence bundle (Priority: P1)

The research lead reads whether the evidence bundle regenerated from a clean checkout and fresh build (arm B) has the
same content as the bundle of the main checkout's run (arm A) and of a repeat in the same build tree (arm A'), with the
content root hashes of all three and the file-level identity rate, before the paper may say the evidence bundle is
reproducible.

**Why this priority**: the paper's reproducibility statement (C20-R1, C20-R4) rests on this entry alone.

**Independent Test**: `research.r6_e26` compares planted bundles: three identical bundles give `support`; a bundle with
one changed content file gives `contrary` naming that file.

**Acceptance Scenarios**:

1. **Given** arms A, A' and B completed and bundled, **When** E26 compares them, **Then** the result records the three
   content root hashes, the count of content files, the count identical between A and B and between A and A', and the
   identity rate A vs B; the outcome is `support` only when all three content roots are equal and the positive control
   was detected.
2. **Given** any content file that differs between A and B (or A and A') or exists in one bundle only, **Then** the
   outcome is `contrary` and every such file is listed with the entry and stage that wrote it and the offset of its
   first differing byte.
3. **Given** environment fields that differ (start and end times, durations, host name, absolute paths, process ids,
   executable and build-tree hashes), **Then** they are listed by field and never change the outcome.

---

### User Story 2 - A positive control proves the comparison sees a difference (Priority: P1)

Before trusting "identical", the reader sees that a planted test-only stage that writes a random token into one
content file was reported as the only mismatch when enabled, and that this stage never enters the release bundle.

**Why this priority**: without it an identity verdict could come from a comparison that never looks.

**Independent Test**: the planted control run produces exactly one mismatching file, the token file; a comparison that
misses it (or reports any other file) makes the outcome `not_estimable` with the reason.

**Acceptance Scenarios**:

1. **Given** the control stage enabled for a pair of otherwise identical bundles, **When** they are compared, **Then**
   exactly the token file differs and the control is recorded as detected.
2. **Given** the control not detected, or detected together with another mismatching file in the control pair,
   **Then** the outcome is `not_estimable` with the reason "positive control not detected" (or the extra files named).
3. **Given** the release bundle, **Then** it holds no control token file.

---

### User Story 3 - Incomplete runs are visible, never silently repeated (Priority: P2)

When one of the pipeline runs fails or an entry ends `not_run` in one arm only, the result says so with the exit code
and the failing step instead of retrying.

**Independent Test**: a planted arm with a failed step gives `not_estimable` naming the arm, step and exit code; a
planted `not_run` count that differs between arms is reported.

**Acceptance Scenarios**:

1. **Given** an arm whose pipeline run exited non-zero or produced no bundle, **Then** the outcome is `not_estimable`
   with the arm, the failed step and its exit code, and nothing is re-run.
2. **Given** the `not_run` entries of A and B differ, **Then** the difference is listed (the counts must be equal) and
   the outcome is `contrary` (the bundles differ as records).

### Edge Cases

- A bundle that fails its own hash verification: that arm is invalid; outcome `not_estimable` naming it.
- An entry not offline (provider or local model cost class) appears as `not_run` in every arm and must match as a record.
- Same-build repeat differs while A vs B matches: still `contrary` (the falsifier names A vs A' too).
- The control token file appears in a release bundle: refused before comparison (a defect, outcome `not_estimable`).
- More than one mismatch: every one is listed; none is classified away.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E26 MUST run the preregistered entry unchanged: the runner refuses a changed entry (hash check against
  `9e9e56eb...`).
- **FR-002**: The arms are exactly those of the entry: A (main checkout's Release build of the evidence build), B
  (clean-room: fresh detached worktree at the evidence build's source commit and preset, fresh configure and build,
  fresh run folder) and A' (A repeated in the same build tree); every arm reruns every registered offline entry (no
  committed result reused); entries of another cost class are `not_run` in every arm and compared as records.
- **FR-003**: The comparison covers every content file of the bundles (a census); the primary metrics are content root
  hash identity A vs B and the file-level identity rate A vs B (byte-identical content files divided by the union of
  the two bundles' content paths; a file present in one bundle only counts as not identical); no test and no interval.
- **FR-004**: Every mismatch MUST be listed with its path, the entry and stage that wrote it (from the lineage records)
  and the offset of the first differing byte; none is excluded.
- **FR-005**: The volatile fields frozen in E26 (start and end UTC, durations, host name, absolute paths, process ids,
  executable and build-tree sha256) are compared descriptively only and never change the outcome; the wall time per
  stage of each arm (an E26 secondary) is reported the same way, descriptively, from the start and end times each entry's run manifest keeps in the
  bundle's environment part.
- **FR-006**: A positive-control stage, enabled only for the control comparison, writes a random token into one content
  file; it MUST be the only mismatch reported for the control pair, and it MUST never appear in a release bundle.
- **FR-007**: Outcome classes: `support` when the content roots of A, B and A' are equal and the positive control was
  detected; `contrary` when any content file differs between A and B or A and A' (including a `not_run` difference);
  `not_estimable` with the reason when an arm failed, a bundle is invalid, or the positive control was not detected
  cleanly; `null` does not apply (census). A failed run is reported with its exit code and never repeated.
- **FR-008**: The result is recorded under docs/lab/engineering/rounds/round6/results/E-26/ with manifest (evidence
  source commit, preset, compiler full version, seeds, fixture-set hash), attempts, deviations, result.md and
  census.json; `not_run` of the whole entry is a blocker.
- **FR-009**: Offline only: zero outbound connections, 0 USD, no provider or local model connection; recorded data and
  offline engines only (LLM evidence from recorded data labelled with model and date; a mock arm is a pipeline check,
  never evidence); the main checkout is left unchanged by the clean-room arm.
- **FR-010**: E26 reports no p-value, enters no claim family and moves no claim reason.

### Key Entities

- **Arm**: one complete pipeline run (A, B or A') with its exit codes per step and its bundle.
- **Bundle**: the evidence bundle of an arm: a content part (canonical results and tables) with its content root hash
  and an environment part (volatile fields).
- **Mismatch**: a content file that differs or exists in one bundle only, with entry, stage and first differing offset.
- **Positive control**: the planted token stage and its detection record.
- **Census**: per pair (A-B, A-A') the content file count, identical count and identity rate, plus the mismatch list.

## Success Criteria *(mandatory)*

- **SC-001**: On planted bundles the comparison reports 3 identical bundles as `support` and 1 changed content file
  out of N as `contrary` naming exactly that file (100% of planted mismatches found, 0 false mismatches).
- **SC-002**: The positive control is the only mismatch of its pair in 100% of planted control runs, and 0 release
  bundles contain the token file.
- **SC-003**: Environment-only differences change the outcome in 0 planted cases.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e26)"` passes (Total Tests: 1).

## Assumptions

- The pipeline (MG-786), journal (MG-789), self-check (MG-790), bundle (MG-791), clean room (MG-795) and lineage
  (MG-796) are the instruments; E26 adds the three-arm comparison, the census and the positive control only.
- The run of record happens once, on the evidence build, after every other registered entry has a result.
- E26 is offline and descriptive; no human evaluation is involved.
