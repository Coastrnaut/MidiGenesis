# Feature Specification: Resume a killed run-all --rerun-all without losing finished entries

**Feature Branch**: `feat/group-8-evidence-tools`
**Feature id**: MG-4536 (repairs MG-950's resume of `mg_evidence run-all`)
**Created**: 2026-12-23
**Status**: Draft
**Input**: "A killed `mg_evidence run-all --rerun-all` is resumed without repeating or deleting finished entries. Today
--resume refuses --rerun-all, so the resume plans with rerun_all false; plan.json's rerun_all and the plan hash change,
the reuse check fails for entries the killed run had finished, their E-NN folders are deleted and run again, and the
summary says rerun_all false. Repair: on --resume, take rerun_all from the run folder's plan.json."

## Clarifications

### Session 2026-12-23

- Q: Should a resume refuse whenever its plan differs from the stopped run's plan? → A: No. Only when it cannot read
  the stopped run's `rerun_all` choice (FR-004); a changed registry keeps MG-971's JRS-013 re-run (FR-005), because
  that contract belongs to a gated feature (lead's brief, autonomous default, reported to the lead).
- Q: When is plan.json read on resume, and what may happen before a refusal? → A: Right after the arguments, the
  shared preflight and the spend-stream lock, before the plan is made and before the journal is opened; a refusal
  removes no `.tmp` file and writes no journal record, resume.json, run.log line or summary.
- Q: What counts as "the first entry finished" in the stop-and-resume test? → A: The run is stopped at the test
  pause point that follows the first entry's `done` journal record (found from an uninterrupted reference run's
  list of pause points), so that entry has a `done` record and its folder is complete.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A resumed full rerun keeps the entries it already finished (Priority: P1)

An operator starts a full rerun of every offline evidence entry (`run-all --rerun-all`). The run is stopped part way, by
a crash, a power cut or the operator. The operator resumes it with `run-all --resume <run folder>`. Every entry the
stopped run had finished is kept as it is and is not run again; only the entries that had not finished start; the
summary still says the run is a full rerun.

**Why this priority**: today the resume silently deletes finished results and runs them again, so hours of work are
lost and the run's own record says it was not a full rerun. This is the whole feature.

**Independent Test**: a planted pipeline root with two entries; a `--rerun-all` run is stopped right after the first
entry finishes and is resumed; the test compares the first entry's files before and after the resume and reads
resume.json and the summary.

**Acceptance Scenarios**:

1. **Given** a `run-all --rerun-all` run stopped after its first entry finished, **When** the operator runs
   `run-all --resume <run folder>`, **Then** the first entry is reported reused (it is not in resume.json's `removed`
   or `rerun` lists), each of its files has the same sha256 as before the resume, and only the unfinished entries
   start.
2. **Given** the same resume, **When** it ends, **Then** the run summary says `rerun_all: true` and plan.json is the
   plan the stopped run wrote (same bytes).
3. **Given** a run started without `--rerun-all` and stopped after its first entry, **When** it is resumed, **Then**
   the summary says `rerun_all: false` and the finished entry is reused as before (no change for ordinary runs).

---

### User Story 2 - A resume that cannot read its plan's choice deletes nothing (Priority: P2)

The run folder's plan.json is missing, cannot be read, or holds a `rerun_all` that is neither true nor false, so the
resume cannot know which plan the stopped run used. The resume says so and stops before anything is removed, and every
finished entry's folder stays on disk unchanged.

**Why this priority**: the repair must not trade one silent loss for another: guessing the choice would again re-plan
differently and delete finished folders.

**Independent Test**: the stopped run of Story 1 with its plan.json damaged, then `--resume`; the test checks the exit,
the message and that the first entry's files are all still there with the same sha256.

**Acceptance Scenarios**:

1. **Given** a stopped `--rerun-all` run whose plan.json `rerun_all` was changed to a text value, **When** the operator
   resumes it, **Then** the resume is refused with exit 7, code `evidence.refused.plan_unreadable` and a message naming
   plan.json, and no E-NN folder is removed or changed (every file keeps its sha256; no resume.json lists a removal).
2. **Given** a run folder whose plan.json is missing or is not JSON, **When** the operator resumes it, **Then** the
   resume is refused the same way and nothing is removed.
3. **Given** a stopped run whose experiment registry changed afterwards, **When** it is resumed, **Then** the resume
   follows MG-971's existing contract (JRS-013 of tests/r6/pipeline/resume/journal_resume.cpp, whose test is no
   longer registered): the plan stage's inputs differ, every stage runs again with exit 0 and resume.json names them;
   MG-4536 does not change this, and its own test checks it again.
4. **Given** a stopped run that was started with `--only E81`, **When** it is resumed without `--only`, **Then** the resume
   plans for E81 and what it depends on, as the stopped run did, and keeps the finished entries (FR-008).
5. **Given** the same stopped run, **When** it is resumed with `--only E82`, **Then** the resume is refused with exit 7 and code
   `evidence.refused.plan_differs`, the message names E81 and E82, and no file of the run folder changes (FR-008).

### Edge Cases

- `--resume` given together with `--rerun-all` stays a usage error (exit 2): the run folder decides, not the option.
- A plan.json that has no `rerun_all` field (written before this field existed) is read as `rerun_all: false`, the
  value those runs used.
- A plan.json whose `rerun_all` is not true or false is refused (exit 7) and nothing is removed.
- A resume stopped again and resumed a second time keeps the same value and the same reused entries.
- Temporary `.tmp` files left by the stop are still removed on resume (unchanged behaviour); entry folders are not.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On `--resume`, run-all MUST take the full-rerun choice from the run folder's own plan.json (`rerun_all`)
  and plan with it, so the resumed plan equals the stopped run's plan when nothing else changed.
- **FR-002**: An entry the stopped run had finished (a `done` journal record whose outputs are on disk unchanged) MUST
  be reused on resume: its folder is not removed, its files are not rewritten, and it is not started again.
- **FR-003**: The resumed run's summary MUST report the `rerun_all` value read from plan.json.
- **FR-004**: A missing plan.json, a plan.json that is not a JSON object, or a `rerun_all` that is not a boolean MUST
  be refused with exit 7 and code `evidence.refused.plan_unreadable`, naming plan.json, before anything in the run
  folder is removed or written (no `.tmp` removal, no journal or resume.json write); a missing `rerun_all` field means
  false.
- **FR-005**: A resume whose other inputs changed (registry, entry list, fixture manifest) MUST keep MG-971's
  existing behaviour (JRS-013: every stage runs again and resume.json names them); MG-4536 changes only where the
  `rerun_all` choice comes from.
- **FR-006**: `--resume` with `--rerun-all` MUST remain a usage error (exit 2) with the existing message.
- **FR-008** (research, 2026-12-25; not built yet, tasks.md T015): On `--resume`, run-all MUST take `only` from the run
  folder's plan.json (null = the full set), before the sealed/paid guard decides its closure. If `--only` is typed with
  `--resume` and differs from the stored value, the resume MUST be refused with exit 7 and code
  `evidence.refused.plan_differs`, naming both values, before anything is removed or written. A plan.json whose `only` is
  neither null nor a registered id MUST be refused as `evidence.refused.plan_unreadable`. A missing `only` field is read as
  null.
- **FR-007**: Runs that are not resumed, and resumes of runs started without `--rerun-all`, MUST behave exactly as
  before (same plan bytes, same journal records, same summary).

### Key Entities

- **Run folder**: the folder of one run-all; holds plan.json, journal.jsonl, resume.json, run.log and one E-NN folder
  per entry.
- **plan.json**: the plan the run started with; its `rerun_all` field records whether every entry was to run again.
- **resume.json**: the resume record; lists the journal records read, the files and folders removed and the stages
  run again.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the stop-and-resume test, 1 of 1 finished entries is reused with 0 files changed (sha256 equal) and
  the summary says `rerun_all: true`.
- **SC-002**: In the damaged-plan test, the resume exits 7 and 0 files of the finished entry are removed or changed.
- **SC-003**: With the old behaviour planted back (the resume plans with `rerun_all` false), the test fails on
  SC-001's checks.
- **SC-004**: The registered run-all tests (`governance.r6_pipeline_*`, `evidence.run_all_*`) pass unchanged, and
  the registry-change case of the new test shows MG-971's JRS-013 behaviour (exit 0, every stage run again).
- **SC-005** (research, 2026-12-25; open, tasks.md T016): `evidence.run_all_resume_rerun_all` runs in the product gate by an
  exact-name exception that `mg_gate_scope` reads before the `evidence.` prefix, and the recording gate's log shows it by
  name as Passed.

## Assumptions

- The test uses the planted pipeline root and the existing test pause point (`--test-pause-file`, `--test-pause-at`)
  to stop the run after the first entry's `done` record; no registered entry of the repository runs, and no provider
  is called.
- Lead decision 2026-12-23 (reversible, recorded here): the lead asked for a refused resume when "the plan changed for
  another reason". A refusal on every plan change would break MG-971's gated contract (JRS-013: a registry change
  re-runs every stage with exit 0), which belongs to another feature. So the refusal covers the case where the resume
  cannot read the stopped run's choice (FR-004); a changed registry keeps JRS-013's behaviour (FR-005). Reported to the
  lead.
- A resume of a run folder written before MG-4536 keeps working (missing field means false, the value it was written
  with in practice, because such runs refused `--rerun-all` on resume anyway).
