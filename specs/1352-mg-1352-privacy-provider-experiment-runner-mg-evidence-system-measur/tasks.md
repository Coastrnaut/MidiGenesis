# Tasks: Classify content refusals by the provider's stop reason (MG-1352)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal-classes.md

**Test regex (targeted run)**: `^(backlog\.cap_0066\.ac01_classify_content_refusal_api_stop_re|evidence\.r7_skeleton|governance\.(interface_index|r6_test_honesty|cmake_script_policy|r7_evidence_no_qt))$`

Build target: `mg_evidence` only. Spec ahead: a later build agent implements; nothing here is done yet.

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/1352-mg-1352-privacy-provider-experiment-runner-mg-evidence-system-measur/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-1352/RESUME.md)

Note from the hand-over note of 2026-12-22, word for word: "Deviation noted for review: the 13 kinds of T005 sit in two
logs, because a content refusal ends a song and a second dispatch after it is refused by design (FR halt check)."

## Phase 2: Foundational

- [X] T002 Create tools/evidence/refusal_classes.cpp with a header comment citing MG-1352, MG-1370 and contracts/refusal-classes.md, the `refusalClassesCommand()` factory (name `refusal-classes`, schema `mg.evidence.refusal_classes/1`, options `wire` repeatable and `mock`) and a wire-log reader: `refusedPath` on every path first (exit 7), unreadable → exit 3 `evidence.io.read`, LF lines with a final line break and JSON objects only (else exit 7 `evidence.refusal.damaged`, base name and line); requests in file order per research R1 (`refused` → one request; `dispatch` opens; the next `result` closes; an open dispatch at the next dispatch or end of file is `uncertain`); a `result` without `stop_reason` → exit 7 `evidence.refusal.no_stop_reason`
- [X] T003 Append `Command refusalClassesCommand();  // MG-1352 (refusal_classes.cpp)` to tools/evidence/commands.h, `all.push_back(refusalClassesCommand());` to tools/evidence/commands.cpp and `refusal_classes.cpp  # MG-1352: refusal-classes` to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared lists, append only)

## Phase 3: User Story 1 - each request gets the right class (P1)

**Goal**: content refusal only from the stop reason.
**Independent test**: the class cases of `backlog.cap_0066.ac01_classify_content_refusal_api_stop_re`.

- [X] T004 [US1] In tools/evidence/refusal_classes.cpp implement the class rule of research R2/R3 in this order: `not_sent` (a `refused` line or `failed_before_sending` true); `content_refusal` (`stop_reason` is `refusal` or `content_filter`); `output_problem` (`failure_code` `response.truncated`, `failure_kind` `malformed_response` or `context_exhausted` or `refusal` without a refusal stop reason (note `refusal_kind_without_stop_reason`), answered with stop reason `max_tokens`, `length` or `model_context_window_exceeded`, or an `ok` result with an empty stop reason (note `empty_stop_reason`), or a non-empty stop reason outside the known list of research R3 (note `unknown_stop_reason:<value cut to 32 bytes>`)); `provider_failure` (every other failed result, counting each `failure_kind`); `answered` (the rest)
- [X] T005 [US1] Create tests/evidence/refusal_classes/refusal_classes.cmake (first line `cmake_minimum_required(VERSION 3.25)`; `-DEXE -DWORK`) planting one wire log with one request of each of the 13 kinds of quickstart.md and asserting each class from `--json` (HTTP 500, 529, 429, 401 and a timeout are `provider_failure`, never `content_refusal`: the AC-1 planted fault); print `refusal classes: OK` only when every case of T005 and T008 is met
- [X] T006 [US1] Register `backlog.cap_0066.ac01_classify_content_refusal_api_stop_re` in tests/evidence/CMakeLists.txt (`${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0066_refusal" -P .../refusal_classes/refusal_classes.cmake`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "refusal classes: OK"), comment naming MG-1352 (CAP-0066)

## Phase 4: User Story 2 - each song gets the right outcome (P1)

**Goal**: song outcomes, refusal rate and the halt check.
**Independent test**: the outcome cases of the same test.

- [X] T007 [US2] In tools/evidence/refusal_classes.cpp give each file one outcome by priority `stopped_by_refusal` > `repair_route` > `provider_failure` > `uncertain` > `completed`; fail exit 5 `evidence.refusal.sent_after_refusal` (base name, 1-based request position) when a `dispatch` follows a content refusal in the same file; report per data-model.md: `songs`, `songs_without_answer`, `refusal_rate` as `{refused, songs}` ints, `classes`, `provider_failure_kinds`, `outcomes`, `per_song` (base names), `notes`, `mock` (`mock`/`real`/`unknown`, declared); text form per the contract; never read or print `failure_message`, answer text, prompt, request id or path
- [X] T008 [US2] Extend tests/evidence/refusal_classes/refusal_classes.cmake with five song logs (one per outcome; rate `{1,5}`), a song with a truncated answer and later answers (`repair_route`), a song ending on HTTP 529 (`provider_failure`), a song with a dispatch after a refusal (exit 5, position), a log without stop reasons and a damaged log (exit 7), and a path with an `r6-holdout` component (exit 7, never created)

## Phase 5: Polish

- [X] T009 (2026-12-25: gate 4c, run 20261225T034316Z, has the feature test, governance.interface_index and governance.r6_test_honesty; evidence.r7_skeleton, governance.cmake_script_policy and governance.r7_evidence_no_qt Passed in windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's) Build `--target mg_evidence` through the build token; run the targeted regex through the test token; interface-index check mode (0 defects), `mg_repo_check test-honesty` (OK), `mg_repo_check cmake-script-policy` (OK)
- [x] T010 Run `/speckit-converge`, tick finished tasks, commit (gate 4c review 2026-12-25: converge.md exists, committed in 285fba173e (Converge MG-1352 on 8d6b3e0d23))

## Dependencies

T001 → T002 → T003 → US1 (T004 → T005 → T006) → US2 (T007 → T008) → T009 → T010.

## Parallel opportunities

T005/T008 (test script) can be drafted beside T004/T007 (different files).

## Implementation strategy

MVP is US1 (the class rule, AC-1). US2 gives the song outcome and the halt check; both are required before merge.

## Phase 6: Convergence

- [X] T011 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: backlog.cap_0066.ac01_classify_content_refusal_api_stop_re no. 5045 Passed, case "private") Plant a prompt, a response text, a request id and a key label in the test records and check that none reaches the report per FR-006 (partial)

## Gate 4c review (2026-12-25)

- T009 (closed later the same day from the CI full run): backlog.cap_0066.ac01_classify_content_refusal_api_stop_re passed in gate 4c, but evidence.r7_skeleton, governance.cmake_script_policy and r7_evidence_no_qt are not in the gate's product run.
- T011 open: the planted prompt/response/request-id/key-label case (FR-006) is not written.

Note 2026-12-30: T011 is written (case "private" in tests/evidence/refusal_classes/refusal_classes.cmake: seven planted values, JSON and text
report); not run. The box waits for the log of the gate.
