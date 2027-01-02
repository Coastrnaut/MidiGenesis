# Tasks: the adherence report shows whether a PICKUP sounds (MG-2724, extends MG-831)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/adherence-pickup.md

**Feature CTest regex**: `^(backlog\.r8_451\.ac0[1-4]|core\.r6_adherence_planted|mcp\.r6_evaluate_adherence|backlog\.r8_359\.ac02|unit\.r6_mcp_validate_matches_cli|core\.mgl_guide_examples_lint)$`;
touched areas: `core\.r6_adherence.*`, `mcp\..*adherence.*`, `cli\.studio.*adherence.*` and `ctest --preset agent-ninja-product`
(tests/ CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: `sounds_before_downbeat` computed with `<=` → case `on_downbeat` (first note at 480) fails.
- F2: drum tracks skipped when finding the first note → case `drum_pickup` fails.
- F3: the pickup part written for plans without PICKUP (requested 0) → case `no_pickup` (byte-identical report) fails.
- F4: the pickup pass added to `failed` → case `failed_unchanged` fails.
- F5: the near-name engine hint changed to "did you mean 'X'?" → `backlog.r8_451.ac03` fails.
- F6: the missing-header hint changed to "add the header first" → `backlog.r8_451.ac04` fails.

## Phase 1: Setup

- [x] T001 Add tests/core_standalone/adherence_pickup_check.cpp (links mg_core and mg_mcp, as
  r6_evaluate_adherence_check does in tests/adherence.cmake, for the MCP case; prints "adherence_pickup_check: OK") and register
  `backlog.r8_451.ac01` in tests/adherence.cmake (TIMEOUT 300, PASS_REGULAR_EXPRESSION on the OK line)
- [x] T002 Add tests/r6/mgl_parity/hint_text_check.cpp (links mg_core only and runs the `midigenesis` and
  `midigenesis_mcp` executables passed as arguments, as parity_check.cpp does, tests/mcp/CMakeLists.txt:167-170; modes
  `engine` and `header`) and register `backlog.r8_451.ac03` (`engine`) and `backlog.r8_451.ac04` (`header`) in tests/mcp/CMakeLists.txt
  next to `unit.r6_mcp_validate_matches_cli`; register `backlog.r8_451.ac02` in tests/mgl/CMakeLists.txt as
  `mg_core_tests mgl_guide_examples_lint_check "${PROJECT_SOURCE_DIR}"` (same program as `core.mgl_guide_examples_lint`)

## Phase 2: User Story 1 - pickup part (P1)

- [x] T003 [US1] In include/midigenesis/analysis/brief_adherence.h add `struct PickupTarget {std::string length; Rational quarters;}`
  and `std::optional<PickupTarget> pickup` to `InstrumentPlan`; in src/analysis/adherence/adherence_instrument.cpp
  `instrumentPlanFromMgl` set it only when `doc.pickup` is set (length as the plan writes it, quarters exact)
- [x] T004 [US1] In `adherenceInstrumentJson` add, only when `plan.pickup`, `out["pickup"]`: requested {length, ticks}, realised_ticks,
  downbeat_tick (the end of the song's first bar when that is shorter than the second, else 0), first_note_tick (earliest note start over
  every track, drums included, or null), margin_ticks (downbeat - first note, or null), sounds_before_downbeat ("true only when a first
  note exists and its tick is less than the downbeat tick"). Every tick in the song's PPQ, null when a length gives no whole tick. Never
  push it to `failed`; the schema name stays (FR-008)
- [x] T005 [US1] Cases in tests/core_standalone/adherence_pickup_check.cpp: sounding (PICKUP 1/4, upbeat theme, first note 0,
  downbeat 480, true), on_downbeat (song with the bar 0 note removed: 480, false), drum_pickup (only a drum hit in bar 0:
  true), no_notes (null, false), no_pickup (report bytes equal to the report built by the same code path with
  `plan.pickup` unset, and no `pickup` key), failed_unchanged (the `failed` list equal with and without the part),
  baseline (`adherenceBaselineJson` equal with and without the part), mcp (MCP `evaluate.adherence` with `plan` returns
  the same part)

## Phase 3: User Story 2 - hint assertions (P2)

- [x] T006 [US2] `engine` mode in tests/r6/mgl_parity/hint_text_check.cpp: plans with `ENGINE bass_octav` and
  `ENGINE zzzz_nothing`; CLI JSON and MCP `mgl.validate` hints equal "did you mean bass_octave?" and "list registered
  strategies with `midigenesis catalog`"
- [x] T007 [US2] `header` mode: a plan without `MGL 1` (`mgl.parse.missing_header`, hint "add MGL 1 as the first line") and
  a plan with `MGL 2` (`mgl.parse.unsupported_version`, hint containing "write MGL 1"); both forms contain the exact text
  `MGL 1`, in CLI and MCP

## Phase 4: Polish

- [x] T008 (decision 494, amendment 001: planted runs not made) Run planted faults F1-F6, record and revert
- [x] T009 Run the feature regex, touched areas and the product preset through the test token

## Dependencies

T001-T002 first; US1 (T003-T005) and US2 (T006-T007) touch different files and can run in parallel; T008-T009 last.

## Implementation strategy

US1 is the new behaviour and the MVP; US2 adds assertions only.

### Added on 2026-12-31, before the build

- [x] T010 [US1] Cases `no_pickup_bar` (a song that starts with a full bar and a note at tick 0: downbeat 0, margin 0, false) and `other_ppq`
  (a song at PPQ 96: 96 ticks for 1/4), `one_bar`, `shorter_bar` and `longer_bar` (the change of metre at bar 1), and the schema name
  (FR-008) in tests/core_standalone/adherence_pickup_check.cpp, and the part through the real command
  (`studio adherence --plan --score --json`) in tests/cli/studio/adherence/r6_studio_adherence.cmake. Wrong programs: the downbeat always
  at the second bar; the plan's ticks written beside the song's.
- [x] T011 `pickup` in the output schema of `studio adherence` (src/cli/studio/studio_adherence.cpp); renew
  tests/resources/generated/reference/cli/command-catalog.md and cli-reference.md with the branch's other lists.
- Planted fault F7: the downbeat taken as the second bar's start in every song → `no_pickup_bar` fails.
