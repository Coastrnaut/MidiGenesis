# Tasks: `studio stats multiverse` (MG-904)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-multiverse.md, quickstart.md
**Tests**: requested by the spec (FR-006..FR-008, FR-010; SC-001..SC-005)

## Phase 1: Setup

- [x] T001 Declare the MG-904 block in include/midigenesis/analysis/experiment_stats.h: pyJsonDumps(value, indent, compact) (Python json.dumps with sort_keys and ensure_ascii; indent -1 = compact separators), pyFormatFixed(x, digits), pyFormatG3, htmlEscape, multiverseDimensions, validateMultiverse, enumerateSpecifications, sampleSpecifications, failureValue, analyseSpecification, robustnessLabel, specificationCurve(decl, rows, frozen, source), curveSvg(curve)

## Phase 2: Foundational

- [x] T002 Implement src/analysis/experiment_stats_multiverse.cpp statement by statement after stats.py (research D1 sample, D2 format specs, D3 escape, D4 compact JSON for declaration_sha256, D5 first_seed keys, D6 unit order and Python str of units, D7 influence ranking), add it to the mg_core sources and reconfigure the Ninja preset
- [x] T003 [P] Add hand-built tables tests/r6/stats/r7/data/multiverse-baseline-hl.json and multiverse-baseline-mean.json (raw tables plus declarations whose frozen estimate is written by hand from the construction), and mode `multiverse` in tests/r6/stats/r7/r7_stats_check.cpp: every planted case of tests/r6/stats/multiverse_reference.json gives the constructed label, same_sign_share and n; baseline identity on the baseline tables; >512 declaration gives 512 with the preregistered spec; register core.r7_stats_multiverse in tests/core/CMakeLists.txt

## Phase 3: User Story 1 and 2 - curve and SVG (P1)

- [x] T004 [US1] Add src/cli/studio_stats_multiverse.cpp with `stats multiverse`: params per data-model.md (`declaration` object or `declaration_file` string, "exactly one"; `raw` string required; `manifest`, `result` strings optional; `frozen_estimate` number optional); checks in multiverse_main order with the verbatim refusal texts of data-model.md (exit 2 studio.usage.data); frozen estimate precedence result.json > declaration > param with the conflict refusals; result mg.stats.multiverse/1 {schema, curve, svg, svg_sha256, raw_sha256, overrides} (nullable curve keys named in the output schema description under "Keys outside the schema subset", G7a single-type schema rule); catalog record (side effect read) with executed examples; register from addStatsCommands in src/cli/studio_stats.cpp; map --declaration, --raw, --manifest, --result in src/cli/studio_core.cpp
- [x] T005 [US2] Grow tests/r6/runner/test_stats_parity.py with multiverse: write each planted case (robust, fragile, mixed) and the edge tables (>512 specs, first_seed with missing seeds, cluster_percentile with min_clusters below and above, a no-usable-unit specification, all-equal estimates for the flat SVG range, non-ASCII unit and entry names for escaping and the declaration hash) to a temp folder, run the command and compare curve field by field and the SVG bytes with stats.specification_curve / stats.curve_svg; planted perturbation

## Phase 4: User Story 3 and 4 - refusals (P1/P2)

- [x] T006 [US3] Add tests/r6/stats/r7/cases/multiverse.txt with data files (data/multiverse-robust-raw.json, -decl.json, -manifest.json, -manifest-missing.json, -manifest-other.json, -result.json, -result-other.json, -decl-bad.json): captured robust run, run with manifest, run with result.json; refusals: raw sha differs from the declaration, manifest without raw_tables, manifest with another sha, schema not raw/1, unknown dimension, preregistered outside options, bad row status, result.json differing frozen estimate, param differing from the declaration, no frozen estimate, both declaration forms; each refusal checks the reason text; write captures (-DWRITE=ON) and add multiverse to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt
- [x] T007 [US3] Make tests/r6/stats/r7/stats_cli.cmake able to require a text in the refusal output (optional fourth field `| expect: <text>`), keeping the existing case files valid

## Phase 5: Polish

- [x] T008 Regenerate docs/lab/reference/cli/command-catalog.md, the action audit and the scripts/experiments/studio.py client
- [x] T009 Write specs/904-mg-904-studio-stats-multiverse/equivalence-log.md (FR-013)
- [x] T010 Build Release; run core.r7_stats_multiverse, cli.r7_stats_multiverse, governance.r6_stats_parity and governance.r6_multiverse through the build token; `git diff main -- scripts/experiments/stats.py` empty; time a 512-specification curve (SC-004, under 60 s)

## Dependencies

T001 -> T002 -> T003 and T004 -> T005 -> T007 -> T006 -> T008 -> T009 -> T010.

## Parallel examples

T003 data files beside T004; T007 is independent of the library.

## Implementation strategy

MVP: library + labels/baseline (core test), then the command with curve and SVG parity, then the refusals with their
reason texts.

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| A1 | MEDIUM | G7a's single-type schema rule (main 3b357b5b3): the curve holds nullable keys (frozen estimate of a no-usable-unit spec, percentile ranks) that T004 did not place | T004 names them in the output schema description under "Keys outside the schema subset" |
| A2 | LOW | T007 extends tests/r6/stats/r7/stats_cli.cmake, a G7a file now on main | additive optional field only; the six G7a case files stay valid (T010 reruns cli.r7_stats_*) |
| A3 | LOW | spec.md lists FR-013 before FR-012 | left as is (ids unchanged) |

Coverage: FR-001 T004; FR-002 T004, T006; FR-003 T002-T003, T005; FR-004 T002, T005; FR-005 T002, T005; FR-006 T003;
FR-007 T005; FR-008 T003; FR-009 T006-T007; FR-010 T004, T006, T008; FR-011 T010; FR-012 T004, T006; FR-013 T009;
SC-001 T003, T005; SC-002 T005; SC-003 T006; SC-004 T010; SC-005 T010. No constitution conflict, no duplication, no
unresolved placeholder. 13 requirements, 5 success criteria, 10 tasks, coverage 100%, critical issues 0.

## Implementation (speckit-implement 2026-12-07)

All tasks done on feat/mg-903-905-stats-parity-2 (slot-5). Results: core.r7_stats_multiverse OK; cli.r7_stats_multiverse
OK (34 host runs, every refusal text checked); governance.r6_stats_parity OK (16301 stats multiverse values equal to
stats.py); governance.r6_multiverse OK. Lead decision (reversible): pin-manifest rules classify the multiverse captures
(behaviour, cli.r7_stats_multiverse), the CLI inputs (input: raw-table provenance and planted wrong hashes) and
pins/multiverse.json (determinism, core.r7_stats_multiverse).

## Converge (speckit-converge 2026-12-07)

Assessed spec FR-001..FR-013 and SC-001..SC-005 against the code: every requirement has its code and test; no new
tasks appended. stats.py unchanged against main.
