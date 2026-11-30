# Tasks: MG-141 Musical benchmark baseline

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/baseline-tool-cli.md, quickstart.md
**Tests**: required (constitution §V): tests are written and seen failing first.

## Phase 1: Setup

- [x] T001 Create `docs/benchmarks/` and `.autonomy/evidence/MG-141/`

## Phase 2: Foundational tests (red first)

- [x] T002 [P] Write `tests/scripts/test_benchmark_audit.py` (stdlib unittest) against a small synthetic baseline JSON: Pearson r with unknown exclusion and n ≥ 8 rule; constant metric reported as constant; near-duplicate cosine ≥ 0.98 on both profiles within a role; empty-profile strategies listed separately; audit text deterministic; `--check-stale` exit 1 when the Markdown differs
- [x] T003 [P] Write `tests/scripts/test_baseline_tool.py` (stdlib unittest) that copies `docs/benchmarks/round1-baseline.json` and `docs/catalog/fixtures.json` into a temp repo layout, runs `baseline_tool check <temp>` (path from env `MG_BASELINE_TOOL`) expecting exit 0, then mutates one song hash and one metric value and expects exit 1 with `DIFF` lines naming them
- [x] T004 Register `benchmark.round1_audit_unit` (T002), `benchmark.round1_tool_mutation` (T003), `benchmark.round1_baseline` (`baseline_tool check ${PROJECT_SOURCE_DIR}`) and `benchmark.round1_audit` (`benchmark_audit.py --check-stale`) in `tests/CMakeLists.txt` (tool target also built in the Qt-free core preset); record failing build/tests to `.autonomy/evidence/MG-141/red-phase.log`

## Phase 3: User Story 1 - Frozen reproducible baseline (P1) MVP

- [x] T005 [US1] Implement `tests/tools/baseline_tool.cpp` (mg_core only): `generate <repo>` builds songs for the 10 presets × seeds {2026, 7, 99} with preset defaults, the reference song (progressive_trance, 128 BPM, D minor, seed 2026), metrics via `analysis::computeMetrics`, composite via `compositeScore(metrics, weightProfileFor(preset))`, SHA-256 of `writeSmf(compositionToSmf(c))`, strategy profiles for ids in `docs/catalog/fixtures.json` (fixture input/seed from round 1), numbers `%.6f` with `-0.000000` normalised; writes JSON with frozen `preset_ids`, `metric_ids`, `strategy_ids`
- [x] T006 [US1] Implement `check <repo>`: read frozen id lists from the committed file, regenerate restricted to them, compare text field by field, print `DIFF <path>` and exit 1 on difference
- [x] T007 [US1] First record that `git diff 6de8bf2 HEAD -- src/{generators,analysis,core,midi,theory} include/midigenesis/{generators,analysis,core,midi,theory}` is empty (proof that HEAD engines equal the round-1 snapshot) in `.autonomy/evidence/MG-141/engine-diff.log`; then run `generate` once on the baseline build and commit `docs/benchmarks/round1-baseline.json`; T003 and `benchmark.round1_baseline` green in Debug and Release

## Phase 4: User Story 2 - Audit duplicated semantics (P1)

- [x] T008 [US2] Implement `scripts/benchmark_audit.py` (stdlib, `python -I`): metric table (id, category, normalisation note, unknown rate, min/max over the 31 songs), redundancy candidates, constant metrics, near-duplicate strategy candidates, strategies without notes; generate `docs/benchmarks/round1-audit.md`; `--check-stale`

## Phase 5: User Story 3 - Honest known gaps (P2)

- [x] T009 [US3] Add the known-gaps section to the audit generator: only measured statements (e.g. metrics unknown on ≥ 50% of songs, redundancy pairs, near-duplicate pairs, presets whose metric vectors are closest), no quality judgements; regenerate the audit

## Phase 6: Polish

- [x] T010 Full Debug/Release/core CTest green; baseline/scope checks green; commit; gate MG-141; record ledger; push

## Dependencies

T001 → T002, T003 (parallel) → T004 (red) → T005 → T006 → T007 → T008 → T009 → T010.

## Implementation Strategy

MVP = US1 (frozen data + regression test). US2/US3 add the audit.
