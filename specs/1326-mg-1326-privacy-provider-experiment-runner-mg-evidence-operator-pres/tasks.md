# Tasks: Job timing that keeps queue, provider and write time apart (MG-1326)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/job-timing.md, quickstart.md

**Test regex (targeted run)**: `^(backlog\.cap_0040\.ac0[1-3]_[a-z_]+|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$`

**Operator boundary**: no task starts a provider call (real or mock provider) or reads a real run folder; tests use an
injected clock and planted marks/records only.

## Phase 1: Setup

- [X] T001 (waived by the lead 2026-12-25, reversible: no RESUME.md was written, and no other task needs the file) Write RESUME.md (stage, open tasks) in specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/RESUME.md

## Phase 2: Foundational

- [X] T002 (2026-12-24: compiled in slot-5 build2; cap_0040.ac01/02 Passed, testA2) Declare in tools/evidence/job_timing.h: `kJobTimingSchema = "mg.evidence.job_timing/1"`, `kJobTimingCheckSchema = "mg.evidence.job_timing_check/1"`, the mark names, `class JobTimer` (constructor takes `std::function<std::int64_t()> nowMs`, default steady_clock milliseconds; `queued() started() providerSend() providerAnswer() providerCall(durationMs) writeStarted() written() cancelled()`; `record(job, attempt, providerMock, providerCalled) -> mg::Json`), `buildRecord(marksFileText) -> mg::Json` and `checkTiming(const mg::Json&) -> std::string` (empty = ok)
- [X] T003 (2026-12-24: cap_0040.ac01/02 Passed; plant unavailable-filled-with-job red) Implement the record builder in tools/evidence/job_timing.cpp per data-model.md: job "string 1..128 [A-Za-z0-9._-]", attempt "integer >= 1"; derive job_ms, queue_ms, provider_* (source `measured` from send/answer pairs, `audit_duration` from provider_call lines, `unavailable` when provider_called is true with no provider lines, `none_sent` when false), write_ms "written - write_started when `written`; null when `cancelled`", other_ms; null for unknown, never 0; no other fields

## Phase 3: User Story 1 - queue, provider and write shown separately (P1)

**Independent test**: `backlog.cap_0040.ac01_job_interval_contains_provider`

- [X] T004 [US1] (2026-12-24: cap_0040 3/3 Passed; plant span-from-queue red on all 3) `checkTiming` containment and arithmetic in tools/evidence/job_timing.cpp: first send >= started_ms and last answer <= ended_ms, else `provider_outside_job` (a job cannot call its provider while still queued or after it ended), marks non-decreasing (`not_monotonic`), queue_ms + span + write_ms <= job_ms (`parts_exceed_job`), busy <= span when measured
- [X] T005 [US1] (2026-12-24: cap_0040.ac01 Passed, testA2) Create tests/evidence/job_timing/test_job_timing.cpp (program `mg_evidence_job_timing_test`, links mg_evidence_lib) case `ac01`: injected clock advancing queue 300 ms, provider 1200 ms, write 50 ms gives queue_ms 300, provider_span_ms 1200, provider_busy_ms 1200, write_ms 50, other_ms 0, job_ms 1550; provider delay changed to 700 changes only provider fields and job_ms; three calls give span first send to last answer, provider_calls 3, busy <= span; zero queue gives queue_ms 0; sub-millisecond delay gives 0 measured; prints `job timing: OK`

## Phase 4: User Story 2 - unknown provider timing is said to be unknown (P1)

**Independent test**: `backlog.cap_0040.ac02_provider_source_distinct_when_unavailable`

- [X] T006 [US2] (2026-12-24: cap_0040.ac03 Passed, testA2) `source_mismatch` in `checkTiming` (tools/evidence/job_timing.cpp): `unavailable` with any provider number, `measured` without both send/answer marks, `audit_duration` with interval marks, `none_sent` with calls above 0
- [X] T007 [US2] (2026-12-24: cap_0040.ac02 Passed; plant unavailable-filled-with-job red) Case `ac02` in tests/evidence/job_timing/test_job_timing.cpp: provider_called true and no provider marks → `unavailable`, every provider field null (not 0, not job_ms); durations only → `audit_duration` with busy filled and span null; provider_called false → `none_sent`, provider_calls 0; mock header → `provider_mock: true`; cancelled job → write_ms null, ended `cancelled`

## Phase 5: User Story 3 - a dishonest timing record is refused (P1)

**Independent test**: `backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider`

- [X] T008 [US3] (2026-12-24: cap_0040.ac03 Passed; plant provider-copied-removed red) `provider_copied` in `checkTiming` (tools/evidence/job_timing.cpp), checked right after `malformed`: provider span or busy within 1 ms of job_ms while queue_ms > 0 or write_ms > 0; fixed reason order `malformed`, `provider_copied`, `not_monotonic`, `provider_outside_job`, `parts_exceed_job`, `source_mismatch`
- [X] T009 [US3] (2026-12-24: cap_0040.ac03 runs record/check/show through mg_evidence, Passed) Create tools/evidence/job_timing_commands.cpp with `jobTimingCommands()`: `job-timing record --marks FILE --run DIR` (build, check, refuse `duplicate` job+attempt, append one canonical line to `DIR/job-timing.jsonl` whole or not at all), `job-timing check --file FILE` (read-only per-line verdicts, exit 0/5/7), `job-timing show --file FILE` (table per contracts/job-timing.md; refused rows show `refused: <reason>` and no numbers; missing file prints `timing: not_recorded`)
- [X] T010 [US3] (2026-12-24: `job timing: OK`, cap_0040.ac03 Passed in 0.93 s) Create tests/evidence/job_timing/check.cmake (first line `cmake_minimum_required(VERSION 3.25)`): plant marks files and job-timing.jsonl lines for each reason (copied total, outside job, backwards marks, parts exceed, source mismatch, malformed) plus an honest line; assert `job-timing check` reasons and exit 5, honest-only file exit 0, `record` refuses a copied record and writes nothing, a duplicate attempt is refused, `show` prints `refused: provider_copied` with no numbers and `timing: not_recorded` for a folder without the file; prints `job timing: OK`

## Phase 6: Polish

- [X] T011 (2026-12-24: job_timing*.cpp.obj compiled, commands run in cap_0040.ac03) Register in tools/evidence/commands.cpp (`for (auto& c : jobTimingCommands()) all.push_back(std::move(c)); // MG-1326`, append only) and add job_timing.cpp, job_timing_commands.cpp to mg_evidence_lib in tools/evidence/CMakeLists.txt (append only)
- [X] T012 (2026-12-24: tests #3941-3943 listed and Passed; no honesty defect names them; cmake_script_policy Passed) Register in tests/evidence/CMakeLists.txt: `mg_evidence_job_timing_test` (links mg_evidence_lib, mg_apply_flags), tests `backlog.cap_0040.ac01_job_interval_contains_provider` and `backlog.cap_0040.ac02_provider_source_distinct_when_unavailable` (program cases ac01/ac02), `backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider` (cmake -P check.cmake with `-DEXE=$<TARGET_FILE:mg_evidence> -DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0040`), LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "job timing: OK"; add a reviewed entry for program `mg_evidence_job_timing_test` to tests/r6/end_user_paths/honesty-reasons.json; add core-step-dropped rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [X] T013 (2026-12-24: interface-index check reports no job_timing schema, only mg.spend_tariff/1 of MG-1336; no regeneration needed for 1326) Write the `job-timing` summaries and usage strings (mg_evidence `--help`; no docs file) in tools/evidence/job_timing_commands.cpp; run the interface index check (`-DMODE=check`) and regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports the new schema literals
- [X] T014 (2026-12-24: build2 rc 0, cap_0040 3/3 Passed, plan Results filled, no RESUME.md exists) Build `mg_evidence` and `mg_evidence_job_timing_test` only, run the test regex above, fill plan Results in specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → (T004, T006, T008 in job_timing.cpp, sequential) → T005, T007 (one test file, sequential) → T009 → T010
→ T011 → T012 → T013 → T014. US1, US2, US3 are independently testable once T003 exists.

## Strategy

MVP is US1 (containment with injected delays). US2 adds the source labels, US3 the refusals and the commands. Split
(new id, not planned): the paid-run client tests/tools/real_validation.cpp writes marks per song and calls
`job-timing record`.

## Gate 4c review (2026-12-25)

- T001 (waived by the lead later the same day): RESUME.md was never written (T014 notes none exists). It is a work-in-progress aid the feature drops at the end; only the lead can waive it.

## Phase 7: Convergence

- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ab53b5a92e is in main; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5071, 5072, 5073 Passed) Run backlog.cap_0040.ac01 to ac03 on the code of ab53b5a92e or later (record of a job cancelled during a call, named answer before its send) and name the log per US2/AC5, US3/AC3, FR-003 (partial)
- [x] T016 (decision 494, amendment 001: planted runs not made) Turn backlog.cap_0040.ac02 red with plants 1326-open-call-refused and 1326-open-call-guessed, and ac03 with 1326-pairs-not-compared and 1326-late-answer-passes, one saved log each per FR-003, FR-004 (partial)
- [x] T017 (decision 494, amendment 001: planted runs not made) Turn ac03 red with plants 1326-earlier-lines-lost, 1326-unknown-shown-as-0 and 1326-unknown-not-counted, one saved log each per FR-010, FR-011 (partial)
- [x] T018 (decision 494, amendment 001: planted runs not made) Turn ac01 red with plants 1326-no-tolerance, 1326-queue-in-other and 1326-write-in-queue, one saved log each per FR-005, SC-002 (partial)
