# Tasks: MG-3331 Control response at a fixed seed

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-response.md, quickstart.md

**Feature regex**: `^(backlog\.mg3331\.|cli\.studio_plan_response$)`.

**Touched-area regexes** (cycle-time rule 2):
- `^(cli\.studio\.|cli\.studio_plan|core\.r6_energy_response|test_r6_studio_plan)`;
- `ctest --preset agent-ninja-product`, because tests/ and CMake files change.

**Planted faults** (each must make its check fail):
- `inactive-as-small-change`: an inactive track reported as `changed` with a count of 0;
- `override-as-inactive`: an overridden track reported as `inactive`;
- `velocity-folded`: notes and velocity merged into one changed count;
- `hash-only`: the status taken from the song hashes;
- `clamp-silent`: an out-of-range value compiled instead of refused;
- `second-control`: the B plan also changes a second control.

## Phase 1: Setup

- [ ] T001 Create include/midigenesis/mgl/plan_response.h with the types of data-model.md:
  - ResponseReport `{schema "mg.plan.response/1", param, from, to, seed, section, plan_lines_changed, arrangement_same, status: ok|unavailable, diagnostics, failed_value, tracks}`;
  - TrackResponse `{name, role, engine, status: changed|inactive|overridden|rounded|unchanged_at_seed|added|removed, override, requested_a, effective_a, requested_b, effective_b, step: override|ramp|truncated|null, inside, outside, bars}`;
  - BarResponse `{bar, in_section, added, removed, velocity_a, velocity_b, density_a, density_b, articulation_changed, at_limit, no_notes}`.

  Also declare `using LoadFn = std::function<Result<Composition>(const std::string& text, std::uint64_t seed)>` and
  `using EngineParamFn = std::function<std::optional<gen::ParamSpec>(const std::string& engine, const std::string& name)>`,
  `Result<ResponseReport> controlResponse(const ResponseInput&, const LoadFn&, const EngineParamFn&)`. LoadFn returns the
  song and its arrangement cells.

## Phase 2: Foundational

- [ ] T002 In src/mgl/plan_response.cpp:
  - build the A and B plans with `rewrite::planSet` (plan_rewrite.h:64), with `section` passed through;
  - FR-006: compare the two `changed` lists. They must touch the same lines and differ only in the control's value;
  - compile both plans with the LoadFn. A failure gives the report status `unavailable`, with the diagnostics and the value
    that failed;
  - compute arrangement_same: the same section names and bar spans, and the same track names apart from E03_SWING and
    E03_DRUMS.
- [ ] T003 Create tests/core_standalone/plan_response_check.cpp, whose fixture plan text is written in the file. The plan has:
  - a drum track and a bass track with engines that have `energy`;
  - a pad track whose engine has no `swing` parameter;
  - a track with `IN chorus PARAM energy 0.5`;
  - sections verse and chorus.

  Register the program in tests/core/CMakeLists.txt as core.musicxml_voices is registered (`mg_test_program(mg_core_tests
  plan_response_check core_standalone/plan_response_check.cpp)`, linking mg_core, which also holds mgl and orchestration (src/CMakeLists.txt:12). Add one CTest test per case, `backlog.mg3331.<case>`, passing the case name as an argument, with
  PASS_REGULAR_EXPRESSION "plan_response_check: OK" and TIMEOUT 120.

## Phase 3: User Story 1 - what one control changed, bar by bar (P1)

- [ ] T004 [US1] In plan_response.cpp, write the per-track and per-bar comparison:
  - match tracks by name; a track present on one side only is added or removed;
  - per bar: notes added and removed (a multiset of start, pitch and length), the mean velocity (null when the bar has none),
    the notes starting in the bar divided by the beats of its metre, articulation changes, `at_limit` (velocity 1 or 127),
    and `no_notes`;
  - with --section, also the inside and outside totals.
- [ ] T005 [US1] In plan_response_check.cpp, add these cases:
  - `ac02_notes_per_bar` (CX007-0232): energy 0.1 against 0.4 at seed 7 gives per-bar fields for every changed track;
  - `ac03_notes_vs_velocity` (CX007-0238): the ramp-only track has 0 added, 0 removed and velocity_b > velocity_a; the planted
    fault `velocity-folded` fails;
  - `ac04_fields_apart` (CX012-0008): density, velocity and articulation are separate fields;
  - `ac09_not_hashes` (CX015-0169): planted fault `hash-only` fails;
  - `ac10_section` (CX016-0056): with `--section chorus`, changes outside the chorus are counted under `outside`;
  - `ac07_per_instrument` (CX014-0208): every track has name, role and engine;
  - `ac08_one_control` (CX015-0023) and `ac12_context` (CX017-0039): plan_lines_changed holds only energy lines, and
    arrangement_same is true; the planted fault `second-control` fails.

## Phase 4: User Story 2 - why nothing changed (P1)

- [ ] T006 [US2] In plan_response.cpp, give each track one status, in the order inactive > overridden > rounded > changed or
  unchanged_at_seed:
  - inactive: the engine has no ParamSpec of the name (the registry info, as arrangement.cpp:216-224 reads it), and the notes
    are identical;
  - overridden: the compiled arrangement's cells of the track, inside the edited sections, hold P in `params` (or `density`
    for density), and the notes are identical. The override is named {section, track, param, value, source};
  - rounded: the ParamSpec is integer or truncated and floor(A) == floor(B), with step `truncated`;
  - for every track, requested and effective for A and B from the edited sections' cells, with step `override`, `ramp` or
    `truncated` where they differ.
- [ ] T007 [US2] In plan_response_check.cpp, add these cases:
  - `ac01_inactive` (CX002-0003): swing on the pad gives inactive with the engine id; the planted fault
    `inactive-as-small-change` fails;
  - `ac11_overridden` (CX016-0105): section energy 0 against 1 gives the IN-block track overridden, naming chorus, energy 0.5
    and in_block; the planted fault `override-as-inactive` fails;
  - `ac06_effective` (CX014-0179): every track shows its requested and effective values, and the IN-block track names step
    `override`. A planted EngineParamFn that marks `energy` as whole-number for one engine gives `rounded` with step
    `truncated`;
  - `unchanged_at_seed`: a track that reads the control but has equal notes at this seed;
  - `added_removed`: a planted LoadFn adds a track on one side.

## Phase 5: User Story 3 - values that cannot be compared (P2)

- [ ] T008 [US3] Create src/cli/studio/studio_plan_response.cpp with `addPlanResponseCommand`. Declare it in
  src/cli/studio/studio_core.h and register it in src/cli/studio/studio_commands.cpp next to the plan rows.
  - It reads the plan with checkedPlan and the seed with seedOf (studio_plan.cpp:156, 294).
  - It passes `orch::wb::loadPlan` as the LoadFn.
  - Refusals: out of range 0..1 (0..2 for velocity) is `studio.usage.value`, with a message naming the requested value and
    the range; equal values are `studio.usage.same_value`; an unknown param is `studio.usage.param`.
  - Side effect `read`; exit codes {0,1,2,3,4,5,7}.
- [ ] T009 [US3] Create tests/cli/studio/plan/plan_response_cli.cmake and register it in tests/cli/CMakeLists.txt as
  `cli.studio_plan_response` with PASS_REGULAR_EXPRESSION "studio_plan_response: OK" and TIMEOUT 300. Its cases:
  - `ac05_out_of_range` (CX012-0064): `--to 1.4` with density exits 2, names 1.4 and 0..1, and compiles nothing (the planted
    fault `clamp-silent` fails);
  - equal values exit 2;
  - a plan that does not compile at one value gives status unavailable and exit 0;
  - two runs give equal bytes, and the project head and the work folder are unchanged (SC-003).

  Then regenerate command-catalog.md and interface-index.json with their generator, and name both in the commit.

## Phase 6: Polish

- [ ] T010 Through the test pool, run the feature regex, the touched-area regexes and agent-ninja-product, and report the
  result. No provider calls; mg_core stays Qt-free.

## Dependencies

- T001 comes first, then T002 and T003.
- T004 and T005 follow T002.
- T006 and T007 follow T004.
- T008 and T009 follow T006.
- T010 comes last.

The splits: MG-3331b takes T006's overridden and rounded parts with their cases. MG-3331c is the studio window view.

## Parallel example

T003 (the fixture and registration) and T002 (the plan edits) touch different files and can run together.

## Implementation strategy

MVP is US1: the per-bar report with changed and unchanged_at_seed. US2's inactive status comes next, then MG-3331b
(overridden, rounded), then the CLI.
