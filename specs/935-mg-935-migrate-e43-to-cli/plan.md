# Implementation Plan: Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof

**Branch**: `feat/mg-935-937-migration-wave2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/935-mg-935-migrate-e43-to-cli/spec.md`

## Summary

E43's 384-line analysis.py splits in two. The Python keeps the step list: find the holdout songs (caller folder or the
verified holdout through corpus.py), record one `studio validity levels --input SONG --seed S` call per song and seed
(H songs then M songs, stopping a song at its first failed seed, as today) through the MG-909 recording step, write
`steps.json`, and call `mg_evidence entry analyze --entry E43 --run <out_dir> --root <root>` once. That C++ command
reads only listed recorded files, rebuilds the per-song level records with the MG-929 level summary module (the code
behind `studio validity levels --summary rho` and `studio lab check-set`), computes the song rows, metric rows,
controls, the H level manifest and its sha256, the M freeze check against the version 1 manifest, the agreement, the
void rule, the primary (Wilcoxon or sign test, Hodges-Lehmann, MDE) with the G7a statistics, and writes songs.json,
metrics.json, levels-manifest-h.json, the C13 raw table (run of record only) and result.json byte for byte as the old
script. The level summary module gains an options value (seeds, levels, resamples, minimum clusters) with today's
constants as defaults, and its private stats copy is re-bound to the G7a module where the MG-929 goldens stay
byte-identical. Equivalence is proven with `mg_evidence equiv` on D, S and P inputs only; the report goes to
docs/lab/engineering/rounds/round7/equivalence/e43.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 for the step list (`python -I` in tests)
**Primary Dependencies**: mg_evidence entry command and recorded-input reader (shared design D1-D9, group M1),
MG-907 `equiv`, MG-909 recording step; mg_core level summary module (MG-929, include/midigenesis/analysis/level_summary.h)
and the G7a stats port (include/midigenesis/analysis/experiment_stats.h: wilcoxonSignedRank, signTest, hodgesLehmann,
powerWilcoxon, mde, spearman, bh, aucMannWhitney, cliffsDelta, knownGroups, percentileBootstrapCi)
**Storage**: run folder files (JSON, recorded listing, steps.json); no database
**Testing**: CTest `research.r7_equiv_e43` (C++ cases in the shared entry test program plus the equivalence cmake -P
step) and `research.r6_e43` (Python, load path only changed); MG-929 tests `core.r7_levels_summary`,
`cli.r7_levels_summary`, `core.r7_check_set*` stay green unchanged
**Target Platform**: Windows x64 (runs of record); portable standard C++
**Project Type**: CLI tooling (mg_evidence) plus an experiment script
**Performance Goals**: a bounded equivalence run (2 dev songs per stratum, 1 seed, 2 constructs) and the planted
cases finish within the 900 s CTest timeout
**Constraints**: byte-identical run files; no Qt; offline; never registered inputs, out/r6-holdout or its backup;
deterministic resampling only through the module's own generators
**Scale/Scope**: about 100 lines of Python, about 450 lines of C++ (e43.cpp plus the options value in level_summary)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: existing presets, no new toolchain |
| II Offline, deterministic core | pass: level summary keeps its default output; seeded generators only |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; mg_core stays Qt-free |
| IV Verified MIDI correctness | pass: no MIDI handling added; planting stays in `validity levels` |
| V Test-first, evidence-backed | pass: pinned, refusal, key-presence and equivalence tests with the code; equivalence report |
| VI Honest claims | pass: estimates on S inputs never written into the report; unproven fields are deviations |
| VII Provenance and privacy | pass: no holdout content or absolute path in run files (old FR-009 check kept) |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/935-mg-935-migrate-e43-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e43.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e43.cpp              # new: E43 constants table and analysis (registered in the M1 entry registry)
include/midigenesis/analysis/level_summary.h  # options value with registered defaults (MG-929 module)
src/analysis/level_summary.cpp              # options threaded through; private stats re-bound to G7a where identical
scripts/experiments/e43/analysis.py         # step list (50-120 lines)
tests/evidence/entries/e43/                 # fixtures: real captures (D), planted recorded files (P), expected outputs
tests/evidence/entries/test_entries.cpp     # E43 cases added to the shared program (pinned, refusals, describe, overrides, key presence)
tests/r6/e43/test_e43.py                    # load path only -> export of the oracle revision
tests/CMakeLists.txt (or tests/evidence)    # research.r7_equiv_e43 registration
docs/lab/engineering/rounds/round7/equivalence/e43.md
```

**Structure Decision**: one new entry file in the M1 entry folder plus a backward-compatible options value in the
MG-929 module; no new command and no studio catalog change.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| Options value added to the MG-929 module | bounded test runs (one seed, fewer resamples) must stay equivalent to the old bounded runs, and B1 needs one constants source | calling the studio commands would need new flags on two catalogued commands and extra recordings; copying the summary code would create a second source |

## Implementation revision (2026-12-07)

Reversible lead decisions taken at implement (shared with MG-936/937):
1. No `--root` option on the shared `entry analyze` (M1 still edits entry.cpp): the step list writes steps.json
   `context.root` = the repository root relative to the run folder (never absolute); the analysis reads the level-set
   manifest, frozen record and validated_methods.json there.
2. The holdout problem is written to steps.json `context.holdout_problem`; the analysis returns the old not_estimable
   record and writes nothing else.
3. The step list keeps the stop rule and the `ctx.exclude` calls (they decide the next call); steps.json lists per
   song and seed the call number and status (ok, excluded, refused).
4. The fixed-override refusal is the shared `entry.validation.override_fixed` (exit 5), not
   `entry.refused.not_overridable`.
5. The C++ test cases planned for tests/evidence/entries/test_entries.cpp and equiv_entry.cmake are the Python
   harness tests/r6/e43/test_e43_entry.py (the M1 model research.r7_equiv_e59): no shared C++ test program exists on main.
6. The level summary Options value carries seeds, resamples and a cluster-count sink (MG-721 gate counts); levels and
   minimum clusters stay as they are (LEVELS is not overridable; minClusters was already a parameter).
7. R3 (re-binding the module's private stats copy to G7a) is not done: byte identity outranks de-duplication and the
   MG-929 goldens pin the private copy; left to the stats consolidation.
8. The C13 raw table writer is a local port in e43.cpp (M1 adds shared raw-table helpers on its own branch).
