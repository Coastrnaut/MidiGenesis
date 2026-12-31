# Tasks: MG-3047 Recurrence report: exact recurrence and transformed recall labelled apart

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/recall-labels.md

**Feature regex**: `^backlog\.mg_3047\.ac01_(exact_and_transformed_apart|planted)$`

**Regression regex**: `^(backlog\.r8_316\.|cli\.studio_hook_recurrence|core\.theme_recurrence_known_answers|core\.r6_development_detector)`

**Planted faults** (`backlog.mg_3047.ac01_planted`, PASS `hook_recurrence_check recall_planted: OK [(]4 rejected[)]`): an exact place labelled transformed; a transposed place labelled exact; `half_speed` dropped from a half-speed place; `recall_counts.exact` off by one. Each is refused by `validateRecallLabels` with `recurrence.recall_mismatch`.

**Split**: none (about 2 h). GUI exact/transformed marker: studio window slot.

## Phase 1: Setup

- [x] T001 Register `backlog.mg_3047.ac01_exact_and_transformed_apart` (case `recall`) and `backlog.mg_3047.ac01_planted` (case `recall_planted`) after the `backlog.r8_316` loop in `tests/core/CMakeLists.txt` (line 286), both running `mg_core_tests hook_recurrence_check <case>` with PASS_REGULAR_EXPRESSION `hook_recurrence_check <case>: OK` and TIMEOUT 300, as the loop does

## Phase 2: Foundational

- [x] T002 Add `std::string recall; std::vector<std::string> changes; bool reference = false;` to `HookPlace`, the overload `Json hookRecurrenceJson(const Composition&, const HookRecurrenceReport&, bool recall)` and `Status validateRecallLabels(const Composition&, const Json& report)` to `include/midigenesis/analysis/hook_recurrence.h` (Qt-free)

## Phase 3: User Story 1 - exact and transformed apart (P1)

**Independent test**: `ctest -R "^backlog\.mg_3047\."`

- [x] T003 [US1] Add file-local `recallOf` in `src/analysis/hook_recurrence.cpp`: speed = the one of 1:1, 1:2, 2:1 (the `rhythmFits` speeds, line 117) whose scaled reference gaps are closest; changes in this order: `transposed` (constant `semitones` != 0), `moved_in_scale` (no constant shift), `half_speed` (gaps x2), `double_speed` (gaps /2), `timing_shifted` (a gap differs from the scaled reference gap), `durations_changed` (a duration differs from the scaled reference duration); "empty when exact"
- [x] T004 [US1] Set `recall`, `changes` and `reference` right after `semitones` at the theme/hook site (line 223, reference `out.reference`, marked place else earliest) and the figure site (line 398, reference = first place) in `src/analysis/hook_recurrence.cpp`
- [x] T005 [US1] Implement the three-argument `hookRecurrenceJson` (line 558) in `src/analysis/hook_recurrence.cpp`: with `recall`, `placesJson` (line 415) adds `recall` ("exact" | "transformed"), `changes`, `reference`, and each theme, `declared_hook` and figure adds `recall_counts` {exact, transformed} with "exact + transformed = number of places"; the two-argument form calls it with false, so default output is unchanged
- [x] T006 [US1] Add `recall` (boolean) to the `recurrenceCatalog` params schema and the place description in `src/cli/studio/studio_song_measure.cpp` (lines 127-140); `cmdMelodyRecurrence` (line 121) passes `inv.params["recall"].isBool() && inv.params["recall"].asBool()`
- [x] T007 [US1] Add case `recall` to `tests/core_standalone/hook_recurrence_check.cpp`: build the six-place song of spec User Story 1 in the check (theme recorded, places at bars 1, 9, 17, 25, 33, 41), assert labels, changes, the reference flag and counts exact 2, transformed 4, plus the two-changes and timing cases
- [x] T008 [US1] Add one `--params {"recall": true}` call and a default-output byte comparison with the branch-base output to `tests/cli/studio_hook_recurrence.cmake`, and a refusal for `{"recall": "yes"}` (exit 2)

## Phase 4: Polish

- [x] T009 Implement `validateRecallLabels` (recomputes labels and counts from each place's `note_ids`) in `src/analysis/hook_recurrence.cpp` and add case `recall_planted` with the four faults to `tests/core_standalone/hook_recurrence_check.cpp`
- [X] T010 [P] Regenerate `tests/resources/generated/reference/cli/command-catalog.md` and `cli-reference.md`; run the feature and regression regexes (gate 4c review 2026-12-25: command-catalog.md carries the recall option (line 17849); governance.r6_cli_reference_deterministic and governance.r6_cli_reference_complete passed, so both generated files are current; backlog.mg_3047.ac01_exact_and_transformed_apart, backlog.mg_3047.ac01_planted and cli.studio_hook_recurrence passed in gate 4c test-product.log)

## Dependencies

T001-T002 first; T003 -> T004 -> T005 -> T006; T007 after T005; T008 after T006; T009 after T005; T010 last.

## Parallel examples

T007 (core check) and T008 (CLI script) touch different files and can be written side by side once T006 is done.

## Implementation strategy

One increment: labels in the core report, then the CLI parameter, then the planted check.

## Phase 5: research's sentences of 2026-12-25 (built 2026-12-31 on feat/night-group-4)

What was missing on main: only the two speeds of FR-003. The comparison with the build before the feature (SC-003) and the hook marked
on a later place are on main (c7291e2340, the same change as 27cb22459d) and are not repeated here.

- [ ] T011 [US1] Case `recall` in tests/core_standalone/hook_recurrence_check.cpp: the theme recorded in eighths, played in quarters
  and later in sixteenths (one change, `four_times_speed`), and the other way round (`quarter_speed`).
- [ ] T012 [US1] Quarter and four times speed in `recallChanges` (src/analysis/hook_recurrence.cpp).
- [ ] T013 Run the feature and regression regexes in a build. Wrong programs that T011 catches: three speeds kept; the two new words
  exchanged. Generated lists to renew: none (the catalogue names `changes` without its words).
- [ ] T014 [US1] US1 scenario 7 in case `recall`: a rest added inside a return, and rests that let the same speed and half speed fit equally
  well. Wrong programs it catches: an added rest called exact; the first of two equally good speeds not being 1:1. Written, not built.

- [ ] T015 [US1] No rounding of the scaled gaps and lengths in `recallChanges`, with a case in `recall`: a reference in gaps of 481 ticks, returns at
  double and four times speed as even as ticks allow (one change), and with the last onset two ticks late (timing shifted too). Wrong program it
  catches: the scaled gap rounded down. Written, not built.

T011 and T012 are in the code and were first run green in test-1.log; T014 is written and not built. No gate has run any of them yet, and
they stay open until an outside reader has read them.

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log green.
