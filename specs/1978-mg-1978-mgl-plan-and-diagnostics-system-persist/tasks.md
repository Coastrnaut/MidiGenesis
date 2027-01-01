# Tasks: plan duration fit (MG-1978)

**Input**: specs/1978-mg-1978-mgl-plan-and-diagnostics-system-persist/ (plan.md, spec.md, research.md, data-model.md, contracts/length-fit.md)

**Tests**: requested by the ledger acceptance (`mgl.plan_duration_fit`).

**Feature CTest regex**: `^(mgl\.plan_duration_fit|cli\.mgl_validate_brief_duration|core\.llm_song_plan_divergence|mgl\.genre_style_field|core\.r6_studio_song_flow)$`;
touched areas: the MGL and CLI suites (src/mgl, src/cli changed), the studio song CLI suite (`cli\.studio_song.*`), and
`ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: tolerance without the one-bar floor → case short_brief (20 s brief, 4 long bars) reports a mismatch and fails.
- F2: notice only when the plan is shorter than the brief → case too_long fails.
- F3: `length_fit` not written to the plan event → case stored_read_back (reopen and read the attempt view) fails.

## Phase 1: Setup

- [x] T001 [P] Create fixtures tests/fixtures/mgl/mg1978/: one_minute.mgl (60 s: 30 bars 4/4 at 120), three_minutes.mgl
  (175 s, with one TEMPO change and a pickup), long_bars.mgl (4 bars 7/4 at 60), brief_180.json and brief_none.json
  (brief/1 files, `duration_seconds` 180 and absent)

## Phase 2: Foundational

- [x] T002 Add `struct PlanLengthFit { double planSeconds, briefSeconds, toleranceSeconds; bool fits; }`,
  `std::optional<double> planLengthSeconds(const Document&)` and `std::optional<PlanLengthFit> planLengthFit(const Document&, double briefSeconds)`
  to include/midigenesis/mgl/semantic.h; "nullopt when briefSeconds <= 0 or the plan has no sections"
- [x] T003 Implement them in src/mgl/semantic.cpp: sum over bars (pickup first) of 4 x numerator / denominator quarters
  x 60 / tempo in force; tolerance = max(0.1 x briefSeconds, one bar of the last section); fits = abs(plan - brief) <= tolerance
- [x] T004 [P] Add `std::string formatMinSec(double)` (m:ss, nearest second) and `std::string lengthFitText(const PlanLengthFit&)`
  ("The plan lasts m:ss; your brief asked for m:ss (allowed m:ss to m:ss).") beside them in semantic.h/.cpp

## Phase 3: User Story 1 - AI flow shows the mismatch before realisation (P1) MVP

**Independent test**: `mgl.plan_duration_fit` cases ai_flow_mismatch, ai_flow_fits, no_brief_length, too_long, stored_read_back

- [x] T005 [US1] Add `std::optional<mgl::PlanLengthFit> lengthFit` to `LlmPlanCheck`, `LlmPlanOutcome` and `PlanAttemptView`
  in include/midigenesis/orchestration/llm_song_plan.h (comment: "MG-1978: set only when the brief states a length and the plan does not fit")
- [x] T006 [US1] In `checkLlmPlanReply` (src/orchestration/llm_song_plan.cpp, after the TEMPO/METER comparison) set
  `out.lengthFit` from `mgl::planLengthFit(basis, base.brief.targetSeconds)`, where `basis` is a copy of `doc` whose first
  TEMPO and METER are replaced by the values the draft keeps (`d.brief.tempoBpm`, `d.brief.meterNumerator/Denominator`
  after the comparison), so a kept brief tempo gives the length the song will have, when it is present and does not fit; copy it to
  the outcome where `divergences` are moved (lines ~907, ~1034, ~1074)
- [x] T007 [US1] Write `length_fit` {plan_seconds, brief_seconds, tolerance_seconds} in `putPlanReports` and read it in
  `readPlanReports` (absent key = nullopt) in src/orchestration/llm_song_plan.cpp; do not touch `planConflictSetText`
- [x] T008 [US1] [P] Add the sentence `mgl::lengthFitText(*v.lengthFit)` to `snap.note` next to the divergence sentences in
  src/composer/ai_song_flow.cpp (~line 122)
- [x] T009 [US1] [P] Add `p["length_fit"] = mgl::lengthFitText(...)` only when present in `planJson`, src/cli/studio/studio_song.cpp (~line 309)
- [x] T009b [US1] Add a length case to tests/cli/studio/song/song_flow_check.cpp (`flow` mode, mock plan reply of 1 minute
  for a 180-second brief): the plan JSON carries `length_fit` with the contract text; a fitting reply carries none
  (test `core.r6_studio_song_flow`, registered in tests/core/CMakeLists.txt)
- [x] T010 [US1] Create tests/core_standalone/plan_duration_fit_check.cpp (scripted mock provider replies with the
  fixtures; no network): the five cases above plus case kept_tempo (plan TEMPO 60 against a kept brief 120: the length uses 120) and a check that the repair prompt text is byte-equal with and without a
  length mismatch; register `mgl.plan_duration_fit` in tests/ai_song_flow.cmake (PASS_REGULAR_EXPRESSION
  "plan_duration_fit_check: OK", TIMEOUT 300) with its honesty entry in tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: User Story 2 - `mgl validate --brief` (P2)

**Independent test**: `cli.mgl_validate_brief_duration`, `mgl.plan_duration_fit` case validate

- [x] T011 [US2] Add `Result<std::optional<double>> briefDurationSeconds(const std::string& path)` to src/cli/brief_options.cpp/.h
  (brief/1 `duration_seconds`; hints-style files give nullopt)
- [x] T012 [US2] Add `std::vector<Diagnostic> checkPlanDurationAgainstBrief(const Document&, std::optional<double> briefSeconds)`
  to semantic.h/.cpp giving warning `mgl.sem.brief_duration_mismatch` at the first SECTION line, message per
  contracts/length-fit.md; add the row `{"mgl.sem.brief_duration_mismatch", 'w', ...}` with name "plan length differs from
  the brief" to src/mgl/diagnostic_registry.cpp (and the census list in src/mgl/diagnostic_census.cpp if it enumerates codes)
- [x] T013 [US2] Call it in `cmdValidate` after `checkPlanAgainstBrief` in src/cli/mgl_cli.cpp (warning: `preview->ok` unchanged)
- [x] T014 [US2] Create tests/mgl/cli/mgl_validate_brief_duration.cmake (one_minute.mgl + brief_180.json: warning and exit 0;
  three_minutes.mgl: none; brief_none.json: none; `--json` lists the code) and register `cli.mgl_validate_brief_duration`
  in tests/mgl/CMakeLists.txt next to `mgl.genre_style_field`

## Phase 5: Polish

- [x] T015 Case short_brief (long_bars.mgl against 20 s: fits through the one-bar floor) and the planted faults F1-F3; record and revert
  - The planted runs F1-F3 were not made. Decision 494 applies: none of the five areas. Ordinary tests: mgl.plan_duration_fit and cli.mgl_validate_brief_duration (gate 41). The short brief is tested with 22 s.
- [x] T016 Run the feature regex and the touched-area tests through the test token

## Dependencies

T001-T004 first; US1 (T005-T010) and US2 (T011-T014) both need T002-T004 and touch different files (US2 may run in
parallel with US1 after Phase 2); Phase 5 last.

## Implementation strategy

US1 is the MVP (the ledger's failing case); US2 adds the file check. The studio window display is a split (spec Notes).

## Phase 6: Convergence

- [x] T017 [US1] Add a case to core.ai_song_flow (tests/core_standalone/ai_song_flow_check.cpp) that reads composer::flowSnapshot for a 1:00 plan against a 3:00 brief and checks snap.note holds the length sentence beside the divergence sentences, and none for a fitting plan; the composer note (src/composer/ai_song_flow.cpp:126) is not checked by any test per FR-003, SC-001 (partial)
