# Feature Specification: Crash-resumable pipeline journal

**Feature Branch**: `feat/mg-873-790-ledger-b-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-789 (R6-077), theme T16 (Autonomous evidence pipeline), Round 6 autonomous evidence pipeline; kind build;
cost offline. Informs paper reason C20-R4; moves no claim reason. Builds on MG-786's orchestrator
(`scripts/experiments/evidence.py`) and MG-791's bundle (the content root is the comparison of record).

## Divergence note

pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named tests pass on development fixtures (planted roots and the slot's Release binaries, never of record). The
run of record (a resumed frozen-build pipeline run whose content root equals the uninterrupted run, evidence
`.autonomy/evidence/MG-789/resume-selftest.json`) stays the only open task.

The ledger scope names `run_all.py --resume <run-dir>` and `scripts/r6/pipeline/journal.py`. The owner renamed
scripts/r6 to scripts/experiments on 2026-12-05 and asked for the experiment Python in as few files as reasonable, so
the journal lives in the existing orchestrator and the command is `python -I scripts/experiments/evidence.py run-all
--resume <run-dir>`.

## Why

An unattended run of every Round 6 entry can be stopped by a crash, a power cut or a usage limit. Restarting from
scratch wastes the finished work; restarting by hand invites a half-written file being taken as finished. A journal
that records each stage's inputs and outputs by hash lets the pipeline continue exactly where the evidence is still
valid and nowhere else (Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285: record intermediate results and how each
was produced; write-ahead logging practice: a record is complete only when its checksum verifies).

**Who**: the lead and agents running the pipeline unattended; the paper, which cites one content root per run.

## Definitions

- **Stage**: one step of `run-all`, in this order: `plan` (plan.json), one stage per entry of the plan in plan order
  (its `E-NN` folder; entries that are reused, not run or blocked have no outputs), `summary` (summary.json and
  selfcheck.json, MG-790), `bundle` (bundle.zip and bundle-manifest.json, MG-791).
- **Journal**: `journal.jsonl` in the run folder, append-only, one JSON record per line per stage start and stage
  completion. A record holds its sequence number, event (`start` or `done`), stage, the sha256 of the stage's inputs,
  for `done` the sha256 of every output file (paths relative to the run folder) and the stage's status, and a checksum
  (sha256 of the record's canonical JSON without the checksum).
- **Stage inputs hash**: sha256 over the stage name, the registry sha256, the plan sha256 and the outputs of the stages
  it reads: for an entry stage the plan and its dependencies' outputs, for `summary` and `bundle` every earlier stage.
  Reuse stops at the first stage that cannot be reused and every later stage re-runs (stage order), so a change
  upstream re-runs every later stage.
- **Torn record**: a last journal line that has no line end, does not parse or whose checksum does not verify (the
  process stopped while writing it).
- **Atomic write**: write to a temporary file in the same folder, flush, fsync, rename over the target.
- **Kill point**: a seeded place where a test stops the orchestrator's whole process tree (`taskkill /F /T`): a journal
  append (stage start or completion), inside an atomic write before the rename, or during bundling.

## Clarifications

### Session 2026-12-05

- Q: A new script or part of evidence.py? → A: Part of evidence.py (owner 2026-12-05 few-files rule); `--resume <run-dir>` is a `run-all` option.
- Q: What decides that a stage is reused on resume? → A: Its `done` record verifies, its inputs hash equals the recomputed one, and every listed output exists with the recorded sha256 (an entry folder holds no unlisted file); otherwise that stage and every later stage re-run. Reused stages keep their recorded status, so the summary of a resumed run equals the uninterrupted one.
- Q: What about a damaged record that is not the last one? → A: The journal cannot be trusted: exit 0 with outcome `stale_journal`, nothing is run or removed.
- Q: Where are the torn record and the resume decisions recorded? → A: In `resume.json` and the run log (both environment files of the bundle, MG-791), never in content files, so the content root of a resumed run equals the uninterrupted run's.
- Q: Is "everything downstream" the dependency graph or the stage order? → A: The stage order (every later stage), the conservative choice: a later stage's inputs hash covers all earlier outputs, so an independent entry after a re-run stage also re-runs.
- Q: How are the 60 kill points chosen? → A: The reference run lists every kill point in order; one point of each kind (stage start, stage completion, atomic write, bundling) is always taken, the rest are drawn with the fixed seeds 1..56 from all points (60 points in all), so the set is the same on every run of the test.
- Q: Can a resume contact a provider? → A: No. The pipeline runs offline entries only; a re-run stage starts again from its frozen inputs, never mid-call, and no request is ever resent.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A killed run resumes to the same result (Priority: P1)

An agent's pipeline run is killed. It runs `run-all --resume <run-dir>` and gets the same outputs as an uninterrupted
run, without redoing finished stages.

**Why this priority**: the reason for the journal.

**Independent Test**: `governance.r6_journal_resume` kills a planted three-entry run after one entry and resumes it;
`governance.r6_journal_kill_points` kills at 60 seeded kill points of a reduced registry and resumes each.

**Acceptance Scenarios**:

1. **Given** a run killed after the first entry stage completed, **When** it is resumed, **Then** the completed stages
   are reused (no runner started for them), the rest run, and the bundle's content root equals that of an uninterrupted
   run of the same registry in a folder of the same name.
2. **Given** 60 seeded kill points covering stage starts, stage completions, atomic writes before the rename and
   bundling, **When** each killed run is resumed, **Then** every resumed content root equals the uninterrupted
   reference.
3. **Given** a finished run, **When** it is resumed, **Then** every stage is reused and the content root is unchanged.

---

### User Story 2 - Damaged or changed evidence is never reused (Priority: P1)

**Why this priority**: resuming must never turn a damaged file into evidence.

**Independent Test**: `governance.r6_journal_torn_record` plants a torn last record and a damaged middle record;
`governance.r6_journal_resume` alters a completed stage's output.

**Acceptance Scenarios**:

1. **Given** a journal whose last record is torn, **When** the run is resumed, **Then** the record is ignored, recorded
   as a deviation in resume.json and the run log, and the stage it belonged to re-runs.
2. **Given** a journal with a damaged record before the last one, **When** the run is resumed, **Then** the outcome is
   `stale_journal` (exit 0) and nothing is run or removed.
3. **Given** a completed stage whose output was altered after completion, **When** the run is resumed, **Then** that
   stage and every later stage re-run and resume.json names the altered file.
4. **Given** the test-only no-verification option and the same altered output, **When** the run is resumed, **Then**
   the altered output is reused (showing that verification is what prevents it).

---

### User Story 3 - No partial file is read as complete (Priority: P1)

**Why this priority**: a half-written plan, summary or bundle taken as complete would corrupt the evidence silently.

**Independent Test**: `governance.r6_journal_atomic` stops the orchestrator inside each atomic write before the rename
and checks the target is either absent or the previous complete version, and that resume removes the temporary file.

**Acceptance Scenarios**:

1. **Given** a run stopped inside an atomic write, **When** the folder is inspected, **Then** the target file is absent
   or complete and only a temporary file holds partial bytes.
2. **Given** that folder, **When** the run is resumed, **Then** the temporary file is removed (logged) and never read.
3. **Given** a stage whose `start` record exists without a `done` record, **When** the run is resumed, **Then** the
   stage's partial outputs (its entry folder) are removed before it re-runs.

### Edge Cases

- `--resume` with `--out`, `--dry-run` or `--rerun-all`: exit 2 (usage).
- `--resume` on a folder without a journal: exit 3 (io). A journal without plan.json (killed before the plan was
  written; a fresh run creates the empty journal first) re-runs the plan stage.
- A registry or experiment-list change since the killed run: the plan stage's inputs differ, so every stage re-runs.
- An empty journal (killed before the first record): every stage runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `run-all` MUST append a journal record at every stage start and completion, each with sequence number,
  event, stage, inputs sha256, (on completion) output sha256s and status, and a checksum; the journal MUST be flushed
  and synced after every record.
- **FR-002**: plan.json, summary.json, selfcheck.json, resume.json, bundle.zip and bundle-manifest.json MUST be written
  atomically (temporary file, flush, fsync, rename).
- **FR-003**: `run-all --resume <run-dir>` MUST reuse exactly the stages whose completion record verifies, whose inputs
  hash matches and whose outputs still match their recorded sha256, up to the first stage that does not; that stage and
  every later stage MUST re-run after their partial outputs are removed.
- **FR-004**: A torn last record MUST be ignored and recorded as a deviation; a damaged earlier record MUST give outcome
  `stale_journal` with nothing run or removed.
- **FR-005**: Left-over temporary files MUST be removed on resume and never read.
- **FR-006**: A resumed run MUST produce the same content root (MG-791) as an uninterrupted run in a folder of the same
  name; reuse decisions MUST go to resume.json and the run log only.
- **FR-007**: A test-only option MUST disable output verification on resume (hidden from help), so a test can show that
  verification prevents reuse of an altered output.
- **FR-008**: A test-only pause option MUST stop the orchestrator at the N-th kill point and name it in a marker file,
  so a test can kill the process tree at a known point; without the option the code path does nothing.
- **FR-009**: Resume MUST never send a provider request: only offline entries run, and a re-run stage starts from its
  frozen inputs.
- **FR-010**: Exit codes MUST be the R6-061 classes only: 0 (verdict in `outcome`, including `stale_journal`), 2 usage,
  3 io, 5 validation.

### Key Entities

- **Journal record**: seq, event, stage, inputs_sha256, outputs (path → sha256), status, checksum.
- **Resume record** (`resume.json`): journal records read, torn record (if any), reused stages, re-run stages, the first
  re-run stage and why, removed temporary files and partial folders.

## Success Criteria *(mandatory)*

- **SC-001**: 60 of 60 seeded kill points resume to the uninterrupted content root.
- **SC-002**: 100% of planted torn records and altered outputs are detected and their stage re-runs; the no-verification
  option reuses the planted altered output.
- **SC-003**: 0 partially written files are read as complete in the atomic-write test.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_journal_atomic|governance\.r6_journal_resume|governance\.r6_journal_torn_record|governance\.r6_journal_kill_points)"` passes.

## Assumptions

- Entries of one run are deterministic in content on the same binaries (checked by the reference run of each test);
  timing and host data are volatile and leave the content part (MG-791).
- A killed entry stage re-runs whole: the runner's own files are not journaled one by one, so a stage is the unit of
  reuse.
