# Tasks: MG-3362 Control-to-metric sweep with a planted inert control

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-sweep.md
**Feature regex**: `^(backlog\.mg3362\.|cli\.studio_lab_sweep$)`
**Touched-area tests**: `^(cli\.r6_studio_lab_commands|core\.r6_studio_catalog_schema|governance\.r6_studio_catalog_docs)$`
(the lab rows, and the checks of the regenerated command catalog in tests/cli/studio/catalog/catalog.cmake:12 and 35).

**Planted faults** (each must make its case fail):
- `inert`: a control whose apply does nothing must be `inert`, not `weak` or `responsive`;
- `tempo-leak`: a control that sets the tempo as well as the energy must be `off_target`, naming tempo;
- `shuffled`: scoring a responsive control with the derangement must give a median rho below 0.8;
- `undefined-as-zero`: a cell whose compose fails must be `unavailable` and must not count as rho 0;
- `order`: a control that is both inert and leaking must be `off_target` (precedence).

## Phase 1: Setup

- [ ] T001 Bind and read: confirm `mg_ledger bind MG-3362` points at this folder, and re-read include/midigenesis/ai/ai.h:185-274,
  include/midigenesis/generators/song.h:53-63 and 174, and include/midigenesis/analysis/experiment_stats.h:233.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/control_sweep.h with:
  - `ControlEntry {id, apply, target, sign, offTarget}`;
  - `SweepDesign {settings, seeds, presets, shuffle}`, default settings {0, 0.25, 0.5, 0.75, 1}, seeds 20261203..20261210,
    presets {"techno", "synthwave", "jazz"};
  - `CellResult`, `ControlResult {id, cells, defined_cells, median_rho, verdict, moved}` and `SweepReport`, with
    `Json toJson(const SweepReport&)` (schema `mg.lab.sweep/1`, keys sorted, 6 decimals);
  - `const std::vector<ControlEntry>& shippedControls()` and
    `Result<SweepReport> sweep(const std::vector<ControlEntry>&, const SweepDesign&)`.

## Phase 3: User Story 1 - each steering control moves its target (P1)

**Independent test**: the core check sweeps the shipped controls and reads `responsive`.

- [ ] T003 [US1] In src/orchestration/control_sweep.cpp, build each song: `ConstraintSet{genre}`, `planFromConstraints(c, seed)`,
  `requestFromPlan(p, seed)`, the control's apply, then `composeSong`. The complexity entry calls `applyWizardDials(r, s, 0.5)`.
  The energy entry sets every `r.sections[i].energy = s`.
- [ ] T004 [US1] In the same file, compute per song the mean velocity, the notes per bar, the key (tonic and mode), the tick-0
  tempo and metre, and the section count. Compute per cell `spearman(settings, targets)` (NaN means undefined), and the median
  over defined cells times the sign.
- [ ] T005 [US1] Apply the verdict order "off_target > inert > undetermined > responsive > weak". `undetermined` is "fewer
  than half of the cells have a defined rho". A failed compose makes the cell `unavailable`.
- [ ] T006 [US1] Add `shuffle`: score setting i against the song made at setting (i + 2) mod 5 (research R4).
- [ ] T007 [US1] Create tests/core_standalone/control_sweep_check.cpp and register it in tests/core/CMakeLists.txt with the
  `mg_test_program(mg_core_tests control_sweep_check core_standalone/control_sweep_check.cpp)` pattern (lines 564-568),
  `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags`, tests `backlog.mg3362.ac01` and `backlog.mg3362.ac02`, and
  PASS_REGULAR_EXPRESSION "control_sweep_check: OK". Cases:
  - `ac01_every_control` (P-E-0158): both shipped controls are `responsive` on the default 5 x 8 x 3 design (240 songs; the
    test gets TIMEOUT 900);
  - `ac02_complexity_design` (RR19-0025): Complexity on the full 5 x 8 x 3 design is `responsive`, with 24 cells reported;
  - `shuffled`: the same with shuffle on gives a median below 0.8;
  - `repeat`: two runs give equal `toJson` bytes.

## Phase 4: User Story 2 - inert and leaking controls are caught (P1)

**Independent test**: planted entries built inside the check program.

- [ ] T008 [US2] In control_sweep_check.cpp, add the planted entries and cases:
  - `inert` (P-E-0158, RR19-0025): an apply that does nothing gives `inert`, and the report's pass is false;
  - `tempo_leak`: an apply that sets energy and `r.tempo = 90 + 40 * s` gives `off_target`, with moved naming tempo and the
    settings;
  - `order`: an apply that only sets the tempo gives `off_target`, not `inert`;
  - `undefined_as_zero`: an apply that sets an invalid tempo (below 40, refused as `song.bad_tempo` at
    src/generators/song.cpp:799), so compose fails, gives `unavailable` cells and
    `undetermined`;
  - `off_target_clean`: for the shipped controls, key, tempo, metre and section count are equal across settings in every cell.

## Phase 5: CLI and polish

- [ ] T009 Create src/cli/studio/studio_lab_sweep.cpp (declared in src/cli/studio/studio_core.h) and add the `lab sweep` row
  in `addLabCommand` (src/cli/studio/studio_lab.cpp:664): flags `--control`, `--settings`, `--seeds`, `--presets`, `--out`,
  `--json`; exit 0, 5 or 2 as in contracts/lab-sweep.md, with `studio.usage.control`, `studio.usage.settings` and
  `studio.usage.preset`. Regenerate tests/resources/generated/reference/cli/command-catalog.md and interface-index.json.
- [ ] T010 Create tests/cli/studio/lab/control_sweep_cli.cmake and register `cli.studio_lab_sweep` in tests/cli/CMakeLists.txt
  next to cli.r6_studio_lab_commands (lines 1081-1090). It runs `--control complexity --seeds 2 --presets techno` twice (same
  bytes, and exit 0 exactly when the verdict is `responsive`, else 5), an unknown control (exit 2) and `--settings 2` (exit 2), and checks no file is written
  without `--out`.

## Dependencies

T001 -> T002 -> T003..T006 -> T007 -> T008 -> T009 -> T010. T009 can start after T005.

## Splits

- MG-3362b: the composition wizard's tooltips show the measured effect from a sweep report (GUI, studio window slot).
- The registered-metric target and a Creativity target wait on a research or owner ruling (decision 325).

## Implementation strategy

MVP is US1 (T002..T007). Then US2's plants, then the CLI.
