# Feature Specification: CI signal, concurrency and cancel policy (MG-1011, F27-A)

**Feature Branch**: `round8/mg-1011-1014-buildci` (Round 8 group G3, spec directory `specs/1011-mg-1011-ci-signal-concurrency-cancel-policy`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1011 (Round 8, handle F27-A, group G3). CI signal: concurrency and cancel policy for the
windows, linux and macos workflows. Superseded push runs still cancel, manual runs for record commits are never
cancelled by a newer push; macOS cache-warming compile shards can never turn a run red; test jobs stay blocking; each
workflow summary names the slowest tests and job queue facts from data already in the run; R8F27-AC04 Mac runtime
bottleneck disclosed with timeouts unchanged; R8F27-AC05 Linux runtime/glibc and pin information reported as
information only, never an RC1 veto. A native build.* check reads the three workflow files and fails on planted policy
violations. Paid window: workflow edits stay on the round8 branch, no CI triggered, no timing samples, no change to
Windows build outputs, no lowered timeouts, no extra retries."

## Background (facts this feature starts from)

- Planning note F27 §3 (round8/plan-f27-f06, read-only `gh run list/view` on 2026-12-09): of the last 100 windows-ci
  runs 81 were cancelled, 10 failed and 9 succeeded; most cancellations were newer pushes to main superseding the run
  (each workflow has one concurrency group per ref with cancel-in-progress).
- Runner queueing: in windows-ci run 48393647012 shards 4 and 5 started about one hour after the other shards, so the
  run took 95 min although each shard took 16-22 min. Nothing in the run summary shows this today.
- macos-ci runs 48393646856 and 48364272089: compile shard 1/3 (cache warming only; its own comment says failures are
  ignored) was cancelled after its job limit, the core and qt jobs passed, and the run still concluded `failure`.
- One slow test (core.redaction_long_input under MSVC std::regex) can use most of a 60-min Windows shard. Its fix is a
  product change owned by F10 (bounded scanner), not this feature; this feature only makes such tests visible.
- linux-ci has no step that reports the runner's C runtime (glibc) against the committed runtime pin sets
  (tests/fixtures/runtime-pins/glibc-*); macos-ci has such an information-only step for libsystem_m.

## Clarifications

### Session 2026-12-09

Autonomous run (CLAUDE.md: no blocking questions); each answer is the recommended option, a reversible decision.

- Q: Should push runs on main stop cancelling each other (81/100 cancelled)? → A: No. Push runs keep cancel-in-progress
  (the newest run covers the newest commit, chore C54); the fix is a manual full run that a newer push cannot cancel,
  used for record commits. Push cadence stays the owner's decision (planning note F27 §11 item 3).
- Q: How is a run for a record commit requested? → A: Manually (workflow_dispatch) on the commit's branch; manual runs
  get a concurrency group of their own per run, so neither a push nor another manual run cancels them.
- Q: Which jobs may be non-blocking? → A: Only the macOS cache-warming compile shards. Every build, test and summary job
  stays blocking; information-only steps (runtime/pin reports, queue facts) may not fail a job.
- Q: Where do queue facts come from? → A: From the run's own job records (created, started and completed times that
  GitHub already holds), read by the summary job; no timing is sampled on any host.
- Q: What does "disclose the Mac bottleneck" mean without timing samples? → A: The macOS core and qt jobs write their
  slowest tests (from ctest's own per-test durations of that run) to the run summary; timeouts stay at their current
  values, and the check refuses a lowered or raised timeout on a test job unless the check's recorded values change in
  the same commit with a reason.
- Q: How long may the macOS compile step run before it is ended? → A: 20 minutes, 8 minutes below the 28-minute job
  limit, so set-up (about 3-5 min) and the cache save still fit inside the job limit.
- Q: Which jobs get the extra permission to read the run's job records? → A: Only the job that writes the queue facts
  gets `actions: read` at job level; workflow-level permissions stay `contents: read` (macos-ci keeps its existing
  `actions: write` for cache deletion). Least privilege; no secret is used.
- Q: In which test presets does `build.ci_signal_policy` run? → A: In every preset that registers tests/build.cmake
  (Release, core-only and the Linux/macOS presets); it is a script-only check that needs no compiler, no Qt and no
  Python, and it reads only files in the checkout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A record commit gets a finished CI run (Priority: P1)

The lead needs a complete green run of all three workflows on a record or candidate commit, while other commits keep
arriving on the same branch.

**Why this priority**: "three CIs green on the candidate" is a freeze precondition; with 81 of 100 runs cancelled,
main rarely has a finished run for a given commit.

**Independent Test**: the policy check confirms that each workflow accepts manual runs and that a manual run's
concurrency group is unique per run and not cancellable by pushes.

**Acceptance Scenarios**:

1. **Given** a manual run of windows-ci on a commit, **When** a new commit is pushed to the same branch, **Then** the
   push run starts and the manual run keeps running to its end.
2. **Given** two pushes in a row to a branch, **When** the second push arrives, **Then** the first push's run is
   cancelled as today (superseded runs still cancel).
3. **Given** a workflow file where the manual run shares the push group with cancel-in-progress, **When** the policy
   check runs, **Then** it fails and names the workflow.

---

### User Story 2 - A cache-warming shard can never turn a run red (Priority: P1)

A maintainer reads the macOS run result and needs it to mean "the build and tests passed or failed", not "a cache
warm-up job was slow".

**Why this priority**: two recent macos-ci runs were red only because a cache shard was cancelled.

**Independent Test**: the policy check finds the macOS compile shard job non-blocking with its compile step bounded
below the job limit, and finds every test job blocking.

**Acceptance Scenarios**:

1. **Given** a compile shard whose compile step runs out of time, **When** the step limit is reached, **Then** the step
   ends, the shard still saves its cache, and the run conclusion is decided only by the core and qt jobs.
2. **Given** a planted workflow where a compile shard is blocking (no job-level continue-on-error), **When** the policy
   check runs, **Then** it fails and names the job.
3. **Given** a planted workflow where a test job has continue-on-error, **When** the policy check runs, **Then** it
   fails (test jobs never become non-blocking).

---

### User Story 3 - Slow tests and queue delays are visible (Priority: P2)

A maintainer reading a run summary sees which tests took longest and how long each job waited for a runner, so a
95-min run with 20-min shards is explained without opening every job log.

**Why this priority**: the speed work (F27 P1/P2/P3) needs the facts; today they are spread over job pages.

**Independent Test**: the policy check finds, in each workflow, a summary step that writes the slowest tests and a
step that writes the job queue facts, both unable to fail the run.

**Acceptance Scenarios**:

1. **Given** a finished windows-ci or linux-ci run, **When** the summary job ends, **Then** the run summary lists the
   15 slowest tests and, for every job, its wait before start and its run time taken from the run's job records.
2. **Given** a finished macos-ci run, **When** the core and qt jobs end, **Then** each job summary lists its 15
   slowest tests (R8F27-AC04 disclosure) and the run summary lists the job queue facts.
3. **Given** the job records cannot be read (API error), **When** the queue-facts step runs, **Then** it writes a
   warning and the run result is unchanged.

---

### User Story 4 - Linux runtime and pin information is information only (Priority: P2)

A maintainer sees on every Linux run which C runtime (glibc version and math runtime name) the runner has and whether
a committed pin set covers it, clearly labelled as information, so a new glibc never vetoes the run on the old RC1
rule (R8F27-AC05).

**Why this priority**: runner images move to new glibc versions without notice; the information must be visible and
must not block.

**Independent Test**: the policy check finds the Linux runtime step with continue-on-error, a "(information only)"
name and no exit on mismatch.

**Acceptance Scenarios**:

1. **Given** a runner whose glibc has a committed pin set, **When** the step runs, **Then** it prints the glibc
   version, the math runtime name and "pin set present: glibc-X.Y".
2. **Given** a runner with a new glibc that has no pin set (the "new glibc fixture" of R8F27-AC05), **When** the step
   runs, **Then** it prints "no pin set for this runtime (information only)" and the job result is unchanged.
3. **Given** a planted workflow where the Linux runtime step can fail the job, **When** the policy check runs, **Then**
   it fails and names the step.

### Edge Cases

- A manual run on a branch that is not in the push filter: manual runs work on any branch (workflow_dispatch).
- A compile shard that was never picked up by a runner: core and qt already run with `!cancelled()` and compile what is
  missing; the shard's own result does not decide the run.
- The whole run cancelled by a superseding push: the run conclusion is `cancelled`, not `failure`; this is unchanged.
- A test job that times out: it stays a failure (no timeout-only pass); timeouts are not lowered or raised here.
- Workflow file with CRLF line endings or comments containing `continue-on-error`: the check reads keys, not comments.
- A test registered without a recorded duration: the slowest-test list uses only durations of the current run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the three workflows MUST accept manual runs, and a manual run's concurrency group MUST be unique
  to that run so that no push or other manual run cancels it.
- **FR-002**: Push and pull-request runs MUST keep one concurrency group per workflow and ref with cancel-in-progress
  (superseded runs still cancel).
- **FR-003**: The macOS cache-warming compile shard job MUST be non-blocking at job level, its compile step MUST have a
  step time limit of 20 minutes (job limit 28) and MUST NOT fail the job, and its cache save MUST run whatever the compile
  outcome.
- **FR-004**: Every job that builds the product, runs tests or merges test results MUST stay blocking (no job-level or
  test-step continue-on-error). Build jobs: windows-ci build-release and build-debug, linux-ci build-release. Test
  jobs: windows-ci test and test-summary, linux-ci test and test-summary, macos-ci core and qt. A test step is a step
  whose command runs `ctest` to execute tests.
- **FR-005**: windows-ci and linux-ci MUST write the 15 slowest tests of the run to the run summary; macos-ci core and
  qt jobs MUST each write their 15 slowest tests to the job summary; these steps MUST NOT fail a job.
- **FR-006**: Each workflow MUST write, for every job of the run, its queue wait (start minus creation) and run time
  (completion minus start) from the run's own job records to the run summary; the step MUST NOT fail the run and MUST
  read only the job records of the current run. Only that job gets `actions: read`, at job level; workflow-level
  permissions stay as they are.
- **FR-007**: linux-ci MUST have an information-only step that prints the glibc version, the math runtime name and
  whether a committed pin set under tests/fixtures/runtime-pins/ covers it; the step MUST NOT fail the job.
- **FR-008**: Test job timeouts MUST stay at their current values: windows-ci test 60 min, linux-ci test 60 min,
  macos-ci core 28 min and qt 120 min; no retry option is added to any ctest call.
- **FR-009**: A native policy check, registered as CTest `build.ci_signal_policy`, MUST read the three workflow files
  and fail with the workflow, job and rule named when FR-001..FR-008 are violated; it MUST also run planted negative
  cases (blocking cache shard, cancellable manual run, test job with continue-on-error, Linux runtime step that can
  fail the job, changed test job timeout) and fail if any planted case is not refused.
- **FR-010**: The change MUST NOT alter any Windows build output, preset, compiler flag or test membership; it edits
  workflow files and adds one check script and its registration only.
- **FR-008a**: FR-008 covers test jobs only; the 20-minute compile step limit of FR-003 is a new step limit inside the
  non-blocking cache job and changes no job limit.
- **FR-011**: Workflow edits stay on round8 branches; nothing is pushed to main and no CI run is started before the
  paid window ends (Sat Dec 12 23:59 EST); the first real run is the lead's after the merge.
- **FR-012**: Evidence: the ctest output of `build.ci_signal_policy` (the `ci_signal_policy: OK` line and the five
  planted refusals) from the slot Release tree, named in the feature report with the branch head SHA.

### Acceptance traceability

| Acceptance id | Requirement | Test |
|---|---|---|
| R8F27-AC04 Mac runtime (disclosure part; profiling samples are WIN work) | FR-005, FR-008 | build.ci_signal_policy rules R5, R6 |
| R8F27-AC05 Linux runtime/pin information, no RC1 veto | FR-007 | build.ci_signal_policy rule R8, planted case P4 |
| Plan scope: concurrency/cancel, cancelled shard never red | FR-001..FR-004 | rules R1..R4, planted P1..P3 |

### Key Entities

- **Workflow policy**: per workflow, the concurrency group expression, cancel rule, list of non-blocking jobs and
  recorded test job timeouts.
- **Information-only step**: a step with continue-on-error, `!cancelled()` and "(information only)" in its name.
- **Planted case**: a copy of a real workflow with one rule broken, used only inside the check's scratch folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `build.ci_signal_policy` passes on the three workflow files of the branch and refuses 5 of 5 planted
  cases, each with the rule named.
- **SC-002**: 0 test jobs and 0 build jobs are non-blocking; exactly 1 job (the macOS compile shard) is non-blocking.
- **SC-003**: 3 of 3 workflows accept manual runs that pushes cannot cancel.
- **SC-004**: After the merge, the first macos-ci run with a timed-out compile shard (if any) concludes by its core and
  qt results only (confirmed by the lead from run history; not run during the paid window).
- **SC-005**: 0 timeouts lowered or raised and 0 retry options added (checked by FR-009).
- **SC-006**: 0 changed Windows build outputs: no CMake, source or preset file changes except the check script and its
  registration.

## Assumptions

- GitHub Actions semantics: job-level continue-on-error keeps a failed job from failing the run; a step-level
  timeout-minutes ends the step as failed, which step-level continue-on-error turns into success for the job. A
  job-level time limit still applies to the whole job, so the step limit leaves room for the cache save.
- The `GITHUB_TOKEN` with `actions: read` can list the current run's jobs; macos-ci already holds `actions: write`.
- R8F27-AC04 "Profile ... Samples" is met in this feature only as disclosure from run data; profiling with samples on
  a measurement host is WIN work (F06/F28), not done here.
- The slow-test fix for core.redaction_long_input is F10's (MG-1031 path); not in scope.
- Acceptance references: R8F27-AC04, R8F27-AC05 (round8-master-plan.md §6); plan entry MG-1011 in
  docs/lab/engineering/rounds/round8/round8-plan.md; shared file order S3: MG-1011 -> MG-1012 -> MG-1014.
