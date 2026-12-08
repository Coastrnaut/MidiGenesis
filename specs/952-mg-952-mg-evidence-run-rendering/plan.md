# Implementation Plan: `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest (MG-952)

**Branch**: `feat/mg-950-952-orchestration-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

This feature completes MG-951's finish inside `mg_evidence run`, in run_experiment.py:1445-1481 order:

1. result.json (MG-951);
2. `render_md` (ported, using Python `fmt` and repr);
3. result.md;
4. the wording guard over the rendered text (MG-915 wording library), adding deviation lines;
5. the deviation lines, Notes and the generated report section (MG-915 deviation report over run_inputs with the
   in-memory manifest), merged by merge_section;
6. raw_tables in the manifest;
7. manifest.json;
8. the `--evidence-dir` copy and runner-run.json;
9. the `outcome:` line.

The equivalence test runs:
- MG-951's planted-root dry runs;
- planted result documents through every render branch (support, null, contrary, not_estimable with table and list,
  not_run);
- planted result.md texts through the guard, one per banned wording, plus the exemption and a clean text;
- the guard and MG-915's lint over the repository's result.md files.

All of these compare with `mg_evidence equiv`.

## Technical Context

**Language/Version**: C++20 in tools/evidence. CMake script-mode test; a short Python oracle over run_experiment.py
`render_md`, `wording_problems`, `render_section` and `merge_section` (python -I).
**Primary Dependencies**: mg_evidence_lib (MG-906 canonjson, MG-907 equiv, MG-915 wording and deviation report, MG-951
run driver); mg_core `mg::Json` for result.json and manifest.json (sorted keys, matching write_json's sort_keys=True).
**Storage**: result.md, deviations.md and manifest.json in the output folder; `--evidence-dir` files.
**Testing**: `evidence.r7_run_rendering` (tests/evidence/run/run_rendering.cmake).
**Target Platform**: Windows x64 for runs of record; portable code.
**Project Type**: repository tooling CLI.
**Performance Goals**: rendering and the report take under 1 s per run.
**Constraints**:
- byte-equal result.md and deviations.md;
- manifest.json in write_json's form (indent 2, sorted keys, final newline, no NaN);
- Python repr with insertion order for values inside result.md, which needs an order-preserving reader for the
  analysis report (mg::Json sorts keys, so a small ordered value type is used for rendering only);
- `.6g` through std::format, checked against Python on planted values (1e-05, 0.1, 123456789.0, -0.0, inf);
- no network.
**Scale/Scope**: about 600 lines of C++, one test script, one oracle script, one schema update.

## Research condition 10 census (keys MG-952 reads)

No studio output is read. Result keys:

| key | class | emitter citation | default kept |
|---|---|---|---|
| entry, entry_sha256, mode | required | scripts/experiments/run_experiment.py:1447-1451 (finish adds them on every path); new emitter tools/evidence run (MG-951) | n/a |
| outcome | required | MG-915 result check refuses a result without it (run_experiment.py validate, :810-843) | n/a |
| weight, family, moves, support_rule, exclusions, paper_consequence, margin | required key, nullable value | run_experiment.py:1449-1451 | `-` / none texts of render_md |
| reason, coverage, primary.*, equivalence.* | optional | written by the analysis only on the branches that need them (each scripts/experiments/eNN/analysis.py result; not_run and not_estimable results carry no primary) | render_md's `.get` defaults (None text, `-`, `none (census or check)`, empty coverage) |

## Record identity (rule 5.3), declared in the path map before merge

- runner-run.json `command`: `mg_evidence run --entry Exx ...` instead of `python -I scripts/experiments/run_experiment.py
  Exx ...`. Declared code identity, and its effect on the runner-run.json bytes (runner-run.json is not in the run
  folder's five files, so files_sha256 does not change).
- manifest.json: none.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++; the Python oracle only until MG-963 |
| II Offline, deterministic | pass: no network; deterministic rendering; the git time query is read-only |
| III Modular, safe integrations | pass: no new external surface |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted render branches and banned wordings compared with the oracle |
| VI Honest quality | pass: the wording guard is kept with identical rules; not_run is never worded as null |
| VII Provenance, license | pass: repository-relative paths only |

Post-design re-check: pass.

## Project Structure

```text
specs/952-mg-952-mg-evidence-run-rendering/ (spec, plan, research, data-model, quickstart, contracts/finish.md, equivalence.md at implement, checklists/)
tools/evidence/
├── run_render.h / .cpp      # render_md, Python fmt/repr over an ordered value, the finish steps 2-9
└── run.cpp                  # (MG-951) calls the finish after result.json
tools/evidence/canonjson.*   # + ordered read of the analysis report for rendering (document order kept)
docs/cli/schema/evidence-run.schema.json   # + runner-run.json and the finish fields
tests/evidence/run/
├── run_rendering.cmake      # evidence.r7_run_rendering
└── render_oracle.py         # python -I: run_experiment.py render_md / wording_problems / render_section / merge_section on planted inputs
tests/evidence/CMakeLists.txt  # registers evidence.r7_run_rendering inside if(TARGET midigenesis_ws) (the run comparison starts the studio)
docs/lab/round6/experiments-path-map.md, docs/lab/engineering/rounds/round7/equivalence/orchestration.md
```

**Structure Decision**: rendering lives in its own file, so MG-951's run.cpp only calls it.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Ordered value type for rendering | Python repr of objects follows insertion order; mg::Json sorts keys | sorting would change result.md bytes for analyses that build unsorted objects |
