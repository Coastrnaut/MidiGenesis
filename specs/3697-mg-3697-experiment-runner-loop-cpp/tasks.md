# Tasks: experiment runner loop decisions behind the review server (MG-3697, slice 2)

**Input**: design documents in `specs/3697-mg-3697-experiment-runner-loop-cpp/`
**Gate**: implementation (T004 and later) starts only after slot-3 reports MG-3696 done and its branch is merged into
this one. T001-T003 run at the base revision before experiment.py changes.
**Tests**: requested by the spec (FR-006): the replay test and the unchanged review tests.

## Phase 1: Setup (record the old loop at the base revision)

- [x] T001 Merge the MG-3696 branch (or the integration head that contains it) into feat/mg-3697-runner-loop. Name that revision in tasks.md as the base revision; the old `run()` at this revision is the oracle.
  - Done: f571f1fe9 (MG-3696 slice 1, slot-3) merged as 285d0bda7, the **base revision**. The only conflict was
    .specify/feature.json (this branch's feature pointer kept).
- [x] T002 Write the scripted-run harness and its planted cases in scripts/experiments/review/tests/runner_equiv_test.py.
  - The harness replaces these module names on experiment.py with scripted doubles: `time.monotonic` (with a check that the list is used up exactly), `q.Pressure`, `compare`, `cpu_seconds`, `process_cpu`, `uuid.uuid4`, and the helper calls that would start processes.
  - Every case of spec FR-006 is planted:
    - recommendation; pressure never clears with `max_wait` 0; pressure clears after two polls; pressure unknown;
    - cancel before round 1, mid-round and during verification; old cancel file with a result.json;
    - worker timeout; worker failure; conditional ceiling; aliases, skipped and unresolved choices across 3 rounds;
    - invalid control; unresolved control; reproof failure; card plan; groups plan;
    - 30-second checkpoint; two workers finishing in a scripted order; `remote=True`.
  - Inputs are synthetic or from the dev fixture only, with no private data.
  - Draft done before MG-3696: 22 cases, each confirmed to take its intended path. Two replays against a scratch
    recording at 30fd0091f were byte-identical, so the harness is deterministic. The scratch recording was not
    committed; T003 records at the real base revision.
  - Not covered: the audio hand-off (`objective`) and keymap paths. Their helpers are unchanged Python called
    through `call` actions.
- [x] T003 Run `python -I -B scripts/experiments/review/tests/runner_equiv_test.py --record` at the base revision. It writes scripts/experiments/review/tests/runner_equiv.expected.json with every file written, in write order, and the returned report as `json.dumps` text, and names the base revision. Commit it. Make the planted funk-002 dev run (quickstart step 5) and record its result.json, coverage.json and stdout digests here.
  - Recorded at 285d0bda7 with that revision's binaries (copied out of the slot build): 22 cases. Two further replays
    against the recording are byte-identical.
  - Harness fix before recording: `time.time_ns` is now scripted too. The run receipt holds `started_ns`, so with the
    real clock the receipts and result.json differed on every replay.
  - Planted funk-002 dev run (the plan lives in the slot's scratch script devrun.py; 6 choices: three BASS velocity
    edits, one with a duplicate key that becomes an alias, a control, a refused generator edit and a round-2 choice
    with a condition; 2 workers; `Pressure.busy` replaced because the build machine is loaded). Two runs of the old
    loop give the same masked digests:
    - stdout `38239368b955cf0031a124853a9e08110f497fbd0df66c874dd15f9444fcdf94`
    - result.json `4c06fa79bf401611883f723799c7d1976a29918ccb41a66dc04b3e4dc9eaf13d`
    - coverage.json `874726441027b2215f97b13ed1e037dce9e52033f987d754ad2935fd0ddb1e73`
    - no checkpoint (the run ends inside 30 s); stop `authorized choices exhausted`, no recommendation.
  - Masked beyond the FR-007 list, because two runs of the same old code differ there: each comparison's job folder
    carries a random id, so the proof paths, `manifest` digests, `bytes` and `peak_scratch_estimate` change; and the
    run `receipt`, whose hash covers the clock fields. spec.md FR-007 names them.

## Phase 2: Foundational (engine skeleton and protocol)

- [x] T004 Create tools/evidence/experiment_runner.h and experiment_runner.cpp, and add them to tools/evidence/CMakeLists.txt.
  - The session, event and action types follow data-model.md.
  - `runnerAnswer(op, request)` handles `runner.begin`, `runner.step` and `runner.end` (contracts/review-serve-runner.md).
  - Engine `require` failures become {"raise":{"type":"ValueError","message":M}}.
  - An unknown session or op is a protocol error.
  - Qt-free; `std::stable_sort` only; no clock, process or file access.
  - Done as a C++20 coroutine step engine: the old loop's control flow suspends at each event it needs (a reading,
    a helper answer, the finished comparisons) and resumes on the next runner.step. A worker thread was tried first;
    `<thread>` does not compile in mg_evidence_lib, whose include path puts tools/ledger/process.h before the CRT's.
- [x] T005 Dispatch `runner.*` in tools/evidence/review_serve.cpp, with a session map keyed by id.
- [x] T006 Write the step loop in scripts/experiments/review/experiment.py: a `_runner` driver that applies actions in order.
  - The actions are edit (set, setdefault_from, copy, append), write (atomic), dispatch (pool.submit compare), poll (wait FIRST_COMPLETED), read (now, cpu, cancelled, capacity through `wait_for_capacity`), call (named helper), return and raise.
  - It looks up `time`, `q`, `compare`, `cpu_seconds` and `process_cpu` on the module at call time.
  - `safe(root)` runs before `runner.begin` (research R7).
  - The driver evaluates the engine's specs: references `{"$":PATH}`, path joins, `dict(a, **b)` merges, inline helper
    calls, attributes, sets and the card point difference. Every helper is looked up on the module at call time.
    A helper whose answer the engine does not need runs without a round trip; if it raises, run() raises at once, as
    the old loop did.

## Phase 3: User Story 1 - the runner's decisions are made by the C++ (P1)

**Goal**: every decision of the old `run()` is made by the engine. **Independent test**: core.experiment_runner_equiv.

- [x] T007 [US1] Prologue in experiment_runner.cpp, in the old order (research R7). The `max_wait` check comes first, followed by calls to `budget_for`, then the minimum_gain check, `expand` and `check_groups`. Next come the workspace identity, the lock, `normalized`, `cov.requested` per choice, `cov.expected`, `original_scores`, and the intent and build pins. Last come the row creation and `entry` per choice, with the card checks and the unique-key limit, and the initial report with `rules(plan, base)`.
- [x] T008 [US1] Interruption and capacity in experiment_runner.cpp:
  - the cancel stamp rule;
  - a `wait_for_capacity` result extends deadline, stop_at and end by `waited`, and appends to capacity_waits;
  - the STOPS reasons and `budget`.
- [x] T009 [US1] save() assembly in experiment_runner.cpp, as an ordered report update:
  - controls_complete, control_ids, counts (rows account), stop;
  - cpu_seconds (null when the scope changed), cpu_seconds_process, peak_scratch_estimate, elapsed, pending;
  - the coverage call and its fields;
  - time_to_stop_seconds;
  - the result.json write.
  Use pyRound for every rounded field.
- [x] T010 [US1] Conditional ceiling (call `conditional_limit`, skip pending rows, `conditional ceiling`).
- [x] T011 [US1] Round loop:
  - per phase: conditions (rows ops), skip, alias or todo;
  - dispatch while there is no stop, with one choice at a time when pressure is unknown, and cap max(1, min(90, int(stop_at - now)));
  - completion handling: baseline and fixed timing, track checks, delta_from_original, the acceptance call or "not run", category, useful, the card calls, update, first_gain_seconds;
  - the exception-to-stop rule (research R5);
  - the 30 s checkpoint write and the 0.5 s / 30 s save cadence;
  - after the round: the stop or failure check, alias sharing (setdefault_from with skip seconds, bytes and cached), complete, and save("round complete").
- [x] T012 [US1] Final steps:
  - ten_a (record, link_records), alias categories, choose, the card digest and refusal, group_results, the blocked filter;
  - primary_complete, ranking, shortlist, outstanding;
  - the invalid and unresolved control stops.
- [x] T013 [US1] Verification:
  - order dict.fromkeys(ranking[:top] + selected + control_ids);
  - reprove or the control proof call, shared by key; the verified and verified_controls entries;
  - "reproof failed: " plus text[:300];
  - the drift checks as calls, in the old order;
  - verified_seconds, best_verified_gain, best_comparisons;
  - finalists as copy edits; batches; batch_costs;
  - the audibility and keymap calls; the decision 140 refusal text; the shortlist and recommendation;
  - qualified_titles_per_minute; the handoff call; save("authorized choices exhausted").
- [x] T014 [US1] Remove the old `run()` body from scripts/experiments/review/experiment.py. `run()` and its action driver are together at most 160 lines (SC-004).
- [x] T015 [US1] Register CTest `core.experiment_runner_equiv` in tests/cli/CMakeLists.txt (python -I -B, needs mg_evidence). Build and run it; all scripted cases must be byte-identical (SC-001).
  - core.experiment_runner_equiv: 22 of 22 scripted runs byte-identical (files, write order, report text, clock
    reads). Harness masks, both kept in the recording at the base loop: the experiment.py digest and the fingerprints
    made from it. These are the build fingerprint, each kept report copy's sha256 (`reports/result-*.json` holds the
    build fingerprint) and each run receipt's sha256 (its body lists the script hashes). The recording was re-taken with
    285d0bda7's experiment.py and binaries after those two masks were added; base_revision still names 285d0bda7.

## Phase 4: User Story 2 - every importer keeps working unchanged (P1)

**Goal**: tests, arm.py and morph_stdio.py unchanged. **Independent test**: the review test suite.

- [x] T016 [US2] Run every review test, `core.experiment_rows_equiv`, `cli.experiment_*` and the arm and morph_stdio tests, with no edit to any file under scripts/experiments/review/tests/ apart from the new runner_equiv files. entry_points.expected.json must be unchanged (SC-003).
  - 80 of 80 passed: every CTest that runs scripts/experiments/review/tests, cli.experiment_*, arm, morph and the
    review suites, including core.experiment_entry_points, core.experiment_rows_equiv and
    core.experiment_runner_equiv. No file under scripts/experiments/review/tests/ changed except the runner_equiv pair.

## Phase 5: User Story 3 - no Music number moves (P1)

**Goal**: the dev run is unchanged. **Independent test**: the masked comparison of quickstart step 5.

- [x] T017 [US3] Repeat the planted funk-002 dev run after the swap on the same binaries. Compare it with the T003 digests, masking only the FR-007 fields, and record the result here (SC-002, SC-005).
  - After the swap, on the same binaries apart from the new mg_evidence, the masked digests equal T003's: stdout
    `38239368…cdf94`, result.json `4c06fa79…af13d`, coverage.json `87472644…b1e73`; no checkpoint; same stop. FR-008 holds.

## Phase 6: Polish

- [x] T018 Update docs/cli/README.md (review-serve runner ops) and the "Kept in Python" notes. Run the targeted tests and `ctest --preset agent-ninja-product`, because tests/ and CMake changed.
  - The runner ops and the work kept in Python are documented in scripts/experiments/README.md, next to the review-serve
    paragraph. docs/cli/README.md documents the product CLI and has no mg_evidence or review-serve section (slice 1
    added none either), so nothing was added there.
    agent-ninja-product (the gate's product guards): 2388 of 2388 passed.
- [x] T019 Line count check: experiment.py is at least 150 lines shorter than at the base revision (SC-004). Commit, then report the branch and sha to the lead.
  - experiment.py: 1128 lines at 285d0bda7, 929 now (199 shorter). run() with its action driver (nested): 127 lines
    including blank lines (limit 160).

## Dependencies

- T001 needs MG-3696 done. T002 → T003, both before any experiment.py change.
- T004 → T005 → T006 → T007..T013 (one file, in order) → T014 → T015 → T016, T017 → T018 → T019.
- [P] chances are few, because the engine is one file. T002 (Python harness) can be drafted while waiting for MG-3696.

## Implementation strategy

The MVP is US1 through T015, with replay green. US2 and US3 are acceptance runs on that result. The old body is
removed only after T003's fixture is committed (spec Clarifications).

## Phase 7: Convergence

- [x] T020 Rewrite contracts/review-serve-runner.md and data-model.md to the implemented protocol (runner.begin fields, one event per runner.step, the action and spec forms, the coroutine engine) per plan: protocol (contradicts)
- [x] T021 Record in plan.md and research.md that the engine calls the rows helpers through experiment.py's Python wrappers (the `when` dict keeps its insertion order there), not experiment_rows directly, per plan: structure decision (contradicts)
