# Tasks: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**State 2026-12-31**: written with research's four sentences (spec, session 2026-12-25), syntax checked only. Not built, no test
run and no planted fault run. Every task stays open until a build, the runs and an outside reader.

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
- `fallback-hidden`: a track without its swaps must fail `ac04_engines` and the CLI's swapped engine;
- `rounded-resolution`: rounding to 480 instead of exact fractions must fail the case of 96 against 100 ppq (one tick);
- `track-in-key`: the track index in the note key must fail `notes_not_tracks`;
- `muted-counted`: muted tracks or notes of velocity 0 kept must fail `notes_not_tracks` and `ac02_silent`;
- `heard-hidden`: the label from the notes alone (the rule of before) must fail `changed_in`;
- `silent-counts`: a silent preview counted as one that can be compared must fail `ac02_all_failing`.

## Phase 1: Setup

- [ ] T001 Bind `mg_ledger bind MG-3327` to this folder. Re-read include/midigenesis/orchestration/workbench.h:52-69,
  src/mgl/compiler.cpp:729-760 and include/midigenesis/midi/song_open.h:45-51.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/preview_outcomes.h:
  - `EngineRow {track, declared, swaps}`;
  - `PreviewInput {name, kind, std::optional<Composition> song, std::optional<Error> refusal, engines, file}`;
  - `PreviewRow`, `OutcomeSummary` and `OutcomeReport`, as in data-model.md. Labels are `reference`, `identical`, `changed`,
    `silent` or `unavailable`;
  - `OutcomeReport labelPreviews(const std::vector<PreviewInput>&, std::uint64_t seed)` and
    `Json toJson(const OutcomeReport&)` (schema `mg.preview.outcomes/1`, sorted keys).

## Phase 3: User Story 1 - label each preview against the reference (P1)

**Independent test**: the core check builds Compositions in memory and reads the labels.

- [ ] T003 [US1] In src/orchestration/preview_outcomes.cpp, build per song what is heard: the sorted note keys (channel, start, length,
  pitch, velocity) with `Rational` quarter notes, without muted tracks and notes of velocity 0; the tempo without repeats; per
  channel with a heard note the program in force and the controllers; the system exclusive messages.
- [ ] T004 [US1] Label in the order unavailable, silent, reference, identical, changed. Number the groups by distinct
  output in input order. Set `metadata_differs` (title, track names, sections, text and markers, key and time signature) and
  `changed_in` (`notes`, `tempo`, `programs`, `controllers`) against the reference. Build the summary counts,
  distinct_outputs and insufficient.
- [ ] T005 [US1] Create tests/core_standalone/preview_outcomes_check.cpp and register it in tests/core/CMakeLists.txt with the
  `mg_test_program(mg_core_tests preview_outcomes_check core_standalone/preview_outcomes_check.cpp)` pattern (lines 564-568),
  `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags`, one test `backlog.mg3327.<case>` per case, and
  PASS_REGULAR_EXPRESSION "preview_outcomes_check: OK". Cases:
  - `ac01_identical_and_metadata` (CX007-0098): equal notes give `identical`; track names that differ give `identical` with
    metadata_differs; a refused input gives `unavailable` with its code;
  - `ac01_equal_scores` (draft row AC-2): equal note count and mean velocity but one pitch different gives `changed`;
  - `ac02_all_failing` (CX007-0144): reference plus 3 refusals gives insufficient true;
  - `ac02_twelve_same` (CX007-0144): 12 equal previews give 1 distinct output and 11 `identical`;
  - `notes_not_tracks`: one track against two with the same notes; muted tracks; velocity 0; another channel;
  - `changed_in`: tempo, programs, controllers, all four, and system exclusive, each named and nothing else;
  - `same_sound_other_events`: repeated tempo and program, the order of controllers, a program on an empty channel;
  - `groups`: two equal previews that differ from the reference are one output;
  - `ac04_engines` (CX016-0012): another declared engine with the same notes is `identical`; the swaps with bars and silence;
  - `resolution`: 96 against 100 ppq as exact fractions, and four resolutions whose common multiple passes 2^40;
  - `sc001_mixed` (SC-001): one set of five inputs (reference, identical, changed, silent, unavailable) gives the five labels
    in order, 5 of 5;
  - in `sc001_mixed` too: two runs give equal bytes.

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
    Each track's `engine` is the declared engine, and `LoadResult::engineSwaps` gives its swaps;
  - `.mid` or `.midi` gives `openSong`, with the texts and system exclusive messages of `doc::read`;
  - anything else, fewer than 2 or more than 32 inputs gives exit 2 `studio.usage.input`.

  It writes nothing and exits 0 for any labels. Regenerate the command catalog, the CLI reference and the interface index.
- [ ] T008 Create tests/cli/studio/preview/preview_outcomes_cli.cmake;
  the test makes its files itself (plans, and MIDI files through `studio smf write`). Register
  `cli.studio_preview_outcomes` in tests/cli/CMakeLists.txt beside cli.r6_studio_lab_commands (1081-1090). Cases:
  - the swapped engine (CX016-0012): one plan declares `ra_reversible_palindrome` for one bar, the other the engine that played
    instead. The first shows the swap with its bar, and the second is `identical` (US1 scenario 6; if the first run shows other
    notes, that is a finding for the lead and the case is not weakened, research R2);
  - exit 0 with silent, identical and unavailable outputs (CX015-0123); exit 2 for 1 input, 33 inputs and a `.txt` input (US2 scenario
    4); a truncated `.mid` (only the first four bytes) is `unavailable` with its smf or io code, never zero change;
  - exit 7 (US2 scenario 5): no case. The lead's ruling of 2026-12-31: confirmed by reading at
    src/cli/studio/studio_preview_outcomes.cpp:96, where the shared guard is asked for every input before the first file is read;
  - two runs give the same bytes; the work folder holds no new file.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. T007 needs T004. T008 needs T007.

## Splits

- MG-3327b: the studio preview chooser shows these labels (GUI, studio window slot).

## Implementation strategy

MVP is US1 in the core (T002..T005), then US2, then the CLI with the fallback case.
