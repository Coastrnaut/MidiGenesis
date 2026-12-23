# Tasks: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/preview-outcomes.md
**Feature regex**: `^(backlog\.mg3327\.|cli\.studio_preview_outcomes$)`
**Touched-area tests**: `^(core\.r6_studio_catalog_schema|governance\.r6_studio_catalog_docs)$` (regenerated command catalog,
tests/cli/studio/catalog/catalog.cmake:12, 35) and `^backlog\.r8_332\.ac01_validation_and_compiler_codes_separate$` (fallback_stage_check, tests/core/CMakeLists.txt:108),
whose plan text the fallback fixture copies (read only).

**Planted faults** (each must make its case fail):
- `score-equality`: labelling by a scalar (note count or mean velocity) instead of the key list must fail the "equal scores,
  different events" case;
- `refusal-as-zero`: a refused preview labelled `identical` or `changed` (zero change) must fail the unavailable case;
- `soft-as-silent`: velocity-1 notes labelled `silent` must fail the soft-notes case;
- `metadata-as-change`: a track-name-only difference labelled `changed` must fail the metadata case;
- `fallback-hidden`: an engines row whose played engine equals its declared engine despite a fallback warning must fail US1
  scenario 6;
- `rounded-resolution`: rescaling by rounding to 480 instead of the exact LCM must fail the case of 96 against 100 ppq, where
  a 1-tick offset only differs at the exact resolution.

## Phase 1: Setup

- [ ] T001 Bind `mg_ledger bind MG-3327` to this folder. Re-read include/midigenesis/orchestration/workbench.h:52-69,
  src/mgl/compiler.cpp:729-760 and include/midigenesis/midi/song_open.h:45-51.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/preview_outcomes.h:
  - `EngineRow {track, declared, played, sections}`;
  - `PreviewInput {name, kind, std::optional<Composition> song, std::optional<Error> refusal, engines}`;
  - `PreviewRow`, `OutcomeSummary` and `OutcomeReport`, as in data-model.md. Labels are `reference`, `identical`, `changed`,
    `silent` or `unavailable`. "A preview is available when it is not `unavailable`. A silent preview is available.";
  - `Result<OutcomeReport> labelPreviews(const std::vector<PreviewInput>&, std::uint64_t seed)` and
    `Json toJson(const OutcomeReport&)` (schema `mg.preview.outcomes/1`, sorted keys).

## Phase 3: User Story 1 - label each preview against the reference (P1)

**Independent test**: the core check builds Compositions in memory and reads the labels.

- [ ] T003 [US1] In src/orchestration/preview_outcomes.cpp, compute the LCM L of the available songs' `timeMap.ppq()`. Compute it
  step by step, and stop as soon as it would pass 2^40, returning `studio.usage.resolution`. Build per song the sorted key list (track index, start x L / ppq, duration x
  L / ppq, pitch, velocity, channel), where the channel is the note's track's `channel`
  (score.h:56).
- [ ] T004 [US1] Label in the order unavailable, silent, reference, identical, changed. Number the groups by distinct key list
  in input order. Set `metadata_differs` (title, track names, text and markers, key and time signature) and
  `other_sounding_differs` (`programs`, `controllers`, `tempo`) against the reference. Build the summary counts,
  distinct_outputs and insufficient.
- [ ] T005 [US1] Create tests/core_standalone/preview_outcomes_check.cpp and register it in tests/core/CMakeLists.txt with the
  `mg_test_program(mg_core_tests preview_outcomes_check core_standalone/preview_outcomes_check.cpp)` pattern (lines 564-568),
  `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags`, tests `backlog.mg3327.ac01` .. `ac04`, and
  PASS_REGULAR_EXPRESSION "preview_outcomes_check: OK". Cases:
  - `ac01_identical_and_metadata` (CX007-0098): equal notes give `identical`; track names that differ give `identical` with
    metadata_differs; a refused input gives `unavailable` with its code;
  - `ac01_equal_scores` (draft row AC-2): equal note count and mean velocity but one pitch different gives `changed`;
  - `ac02_all_failing` (CX007-0144): reference plus 3 refusals gives insufficient true;
  - `ac02_twelve_same` (CX007-0144): 12 equal previews give 1 distinct output and 11 `identical`;
  - `resolution`: 96 against 100 ppq, exact LCM;
  - `sc001_mixed` (SC-001): one set of five inputs (reference, identical, changed, silent, unavailable) gives the five labels
    in order, 5 of 5;
  - `repeat`: two runs give equal bytes.

## Phase 4: User Story 2 - silence and unchanged are not errors (P1)

- [ ] T006 [US2] In preview_outcomes_check.cpp, add:
  - `ac02_silent` (CX007-0144): no notes gives `silent`; velocity-1 notes are not `silent`;
  - `ac03_intended_rest` (CX015-0123): a silent preview and a same-value preview give `silent` and `identical`. The command
    path (T008) exits 0 for them;
  - `reference_skip`: when the first input is unavailable and the second silent, the third is the reference.

## Phase 5: CLI, fallback visibility and polish

- [ ] T007 Create src/cli/studio/studio_preview_outcomes.cpp with `addPreviewOutcomesCommand(r)` (declared in
  src/cli/studio/studio_core.h and called in `addBuiltinCommands`, src/cli/studio/studio_commands.cpp:208). Inputs:
  - `.mgl` or `.json` gives `loadPlan(text, seed)` with `current = nullptr`; on failure, the refusal is `planPathRefusal`.
    Each track's `engine` is the declared engine, and every `mgl.compile.engine_fallback` warning sets the played engine and
    adds its section;
  - `.mid` or `.midi` gives `openSongFile`;
  - anything else, fewer than 2 or more than 32 inputs gives exit 2 `studio.usage.input`.

  It writes nothing and exits 0 for any labels. Regenerate the command catalog and interface index.
- [ ] T008 Create tests/cli/studio/preview/preview_outcomes_cli.cmake, with fixtures in tests/cli/studio/preview/fixtures/
  (two plans, one out-of-range plan, one silent .mid and one soft .mid, all made by the test or committed small). Register
  `cli.studio_preview_outcomes` in tests/cli/CMakeLists.txt beside cli.r6_studio_lab_commands (1081-1090). Cases:
  - `ac04_fallback` (CX016-0012): plan A declares the engine that plan B's `ra_reversible_palindrome` one-bar intro falls
    back to. B's engines row shows declared `ra_reversible_palindrome` and the played engine, and the label is `identical`
    exactly when the key lists are equal (research R2);
  - exit 0 with silent, identical and unavailable outputs (CX015-0123); exit 2 for 1 input and for a `.txt` input; a truncated `.mid` (the
    first 10 bytes of a valid file) is `unavailable` with its smf or io code, never zero change;
  - two runs give the same bytes; the work folder holds no new file.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. T007 needs T004. T008 needs T007.

## Splits

- MG-3327b: the studio preview chooser shows these labels (GUI, studio window slot).

## Implementation strategy

MVP is US1 in the core (T002..T005), then US2, then the CLI with the fallback case.
