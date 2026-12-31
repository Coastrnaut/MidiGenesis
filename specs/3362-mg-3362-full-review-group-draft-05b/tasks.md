# Tasks: MG-3362 Control-to-metric sweep with a planted inert control

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-sweep.md
**Feature regex**: `^(backlog\.mg3362\.|cli\.studio_lab_sweep$)`
**Touched-area tests**: `^(cli\.r6_studio_lab_commands|core\.r6_studio_catalog_schema|governance\.r6_studio_catalog_docs)$`
(the lab rows, and the checks of the regenerated command catalog in tests/cli/studio/catalog/catalog.cmake:12 and 35).

**State 2026-12-31**: written with research's eight sentences (spec, session 2026-12-25), syntax checked only. Not built, no test run
and no planted fault run. Every task stays open until a build, the runs and an outside reader. The older text of the tasks (mean
velocity as the target, one verdict over 24 cells, tempo and metre at the first tick) is replaced by the text below.

**Planted faults** (each must make its case fail):
- `constant-cells-left-out`: cells whose target never moves are left out of the median (`verdict_rules`: up, flat, flat is weak);
- `first-tick-only`: only the tempo at the first tick is compared (`planted_off_target`, the accelerando);
- `section-count-only`: only the number of sections is compared (`planted_off_target`, a new label and moved bars);
- `failed-as-zero`: a cell with a failed compose counts as rho 0 (`verdict_rules`: up, failed is responsive; `planted_unavailable`);
- `one-median`: one median over all cells of the control (`verdict_per_preset`: one weak preset in three);
- `loudness-of-all-notes`: the mean over all notes, or over parts that do not play at every setting (`target_and_loudness`);
- `out-replaced`: `--out` replaces an existing file (CLI).

## Phase 1: Foundational

- [ ] T001 Create include/midigenesis/orchestration/control_sweep.h with the types of data-model.md, `shippedSweepControls`,
  `sweepDesign`, `readSweepSong`, `judgeSweep`, `sweepControls` and `toJson`.

## Phase 2: User Story 1 - each steering control moves its target (P1)

- [ ] T002 [US1] In src/orchestration/control_sweep.cpp, make each song: `ConstraintSet{genre}`, `planFromConstraints`,
  `requestFromPlan`, the control's apply, `composeSong`. Complexity calls `applyWizardDials(r, s, 0.5)`; energy sets every
  `r.sections[i].energy = s`. A failed compose leaves no song and keeps the reason.
- [ ] T003 [US1] In the same file, `readSweepSong` (notes per bar, mean velocity per part, the four fields over the whole song)
  and `judgeSweep` (rho per cell, loudness, moved fields, a verdict per preset, the control's verdict and named presets).
- [ ] T004 [US1] Create tests/core_standalone/control_sweep_check.cpp and register `backlog.mg3362.<case>` in
  tests/core/CMakeLists.txt:
  - `full_design` (P-E-0158, RR19-0025; TIMEOUT 900): both controls on 5 x 8 x 3, made once. Every cell is available, nothing off
    target moves, the shuffled scoring is responsive in no preset, and the six verdicts equal the pinned ones;
  - `verdict_rules`, `verdict_per_preset`, `target_and_loudness`: the rules on written numbers;
  - `repeat`: two runs with 2 seeds and 1 preset give equal bytes.
- [ ] T005 [US1] After the first run of `full_design`, read each of the six pairs of control and preset before pinning it: which
  engines of the preset react to section energy, in which bars notes come or go between the settings, and why the count does or
  does not follow the control. Only then write the verdict into `kFound`, with that reading in one sentence beside it. The printed
  verdict alone is no reason to pin it: a verdict that the reading does not explain stays unpinned and goes to research. Any
  verdict other than `responsive` goes to research with the report and the reading, and into the ledger note.

## Phase 3: User Story 2 - inert and leaking controls are caught (P1)

- [ ] T006 [US2] Cases with planted controls: `planted_inert`; `planted_off_target` (an accelerando with the same tempo at the
  first bar, another label, moved bars, another key); `planted_unavailable` (tempo 10 is refused as `song.bad_tempo`).

## Phase 4: CLI and polish

- [ ] T007 Create src/cli/studio/studio_lab_sweep.cpp (declared in studio_core.h, called in studio_commands.cpp) after
  contracts/lab-sweep.md; the row in docs/cli/README.md and in tests/cli/studio/parity/parity-map.json. Renew command-catalog.md,
  cli-reference.md and interface-index.json with the part.
- [ ] T008 Create tests/cli/studio/lab/control_sweep_cli.cmake and register `cli.studio_lab_sweep`: `--control complexity --seeds 2
  --presets techno` twice (same bytes, exit 0 exactly when `responsive`, else 5 with the report), no file without `--out`, a new
  `--out` file, an existing one refused and kept, and the usage refusals.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T007 -> T008; T005 needs a build.

## Splits

- MG-3362b: the composition wizard's tooltips show the measured effect from a sweep report (GUI, studio window slot).
- The registered-metric target and a Creativity target wait on a research or owner ruling (decision 325).

## Implementation strategy

MVP is US1 (T002..T004). Then US2's plants, then the CLI.
