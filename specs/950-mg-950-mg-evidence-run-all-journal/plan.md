# Implementation Plan: `mg_evidence run-all` with its stage journal and `--resume` (MG-950)

**Branch**: `feat/mg-950-952-orchestration-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

A port of evidence.py's run-all path into the MG-906 evidence tool:

- **Plan**: `plan` and `order`, using the MG-908 registry library (index, load, check, order, current_key and
  reuse_check) and the MG-916 evidence-build record reader. `--dry-run` prints the plan.
- **Driver**: `run_all`. It runs the preflight and postflight through the MG-908 selfcheck library, starts each `run`
  entry as a child `mg_evidence run --entry Exx` (MG-951), runs at most `--jobs` entries per wave, and records each
  entry's status and the summary.
- **Journal**: the `Journal` class (read, take, append, reuse, rerun), `stage_inputs`, `outputs_of`, `atomic_write`,
  and the test kill-point hook `point()`. Labels, counts and bytes are evidence.py's.
- **Bundle stage**: the MG-910 bundle writer.

The equivalence test runs evidence.py and the new tool side by side under `mg_evidence equiv` (MG-907):

- the repository's 42 entries, planned with `--dry-run` (row O1);
- a planted root that mirrors the 42 registry rows with synthetic entries and stand-in analyses, run in development
  mode (row O2);
- planted journal damage and kill points, run by the existing MG-789 resume harness with a `--tool` switch.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode tests. The existing Python
pipeline harness (tests/r6/pipeline) gets a tool switch.
**Primary Dependencies**:
- mg_evidence_lib: MG-906 canonjson, files, proc and cli; MG-907 equiv; MG-908 registry and selfcheck; MG-910 bundle;
  MG-916 build record; MG-951 run, called as a child process.
- mg_core `mg::Json`.
**Storage**: the run folder only. It holds plan.json, summary.json, selfcheck.json, selfcheck-probe.json, run.log,
journal.jsonl, resume.json, bundle.zip, bundle-manifest.json and E-NN/ (written by the entry runner).
**Testing**:
- `evidence.r7_run_all` (new): tests/evidence/runall/run_all.cmake.
- `governance.r6_journal_resume` and `governance.r6_journal_kill_points`: the existing names, with a second pass over
  the new tool.
**Target Platform**: Windows x64 (runs of record). The code is portable, so the Linux presets build it. The kill
helper in the tests uses taskkill /F /T on Windows and a process-group kill on Linux.
**Project Type**: repository tooling CLI.
**Performance Goals**:
- The plan takes under 2 s.
- The driver adds less than 1 s per entry on top of the entry runner.
- The kill-point census stays within the existing 3600 s timeout, with both tools run in one test.
**Constraints**:
- Byte-equal outputs to evidence.py (dumps: two-space indented, sorted keys, final newline; canon_json journal lines).
- RUNNER_VERSION is unchanged (r6-runner/1.0.0): it is part of the reuse key and of frozen.json, so changing it would
  make every committed result non-reusable.
- No network library. No registered mode in tests. No holdout. No provider.
**Scale/Scope**: about 900 lines of C++, one CMake test script, one schema file, and a harness switch in two Python
test helpers.

## Research condition 10 census (keys run-all reads from another program)

| key | file | class | emitter citation | old default kept |
|---|---|---|---|---|
| `outcome` | E-NN/result.json | required | scripts/experiments/run_experiment.py:1445-1454 (`finish` writes result.json on every path, outcome included); new emitter tools/evidence run (MG-951/952) | n/a (missing means technical failure, exit 5) |
| `reason` | E-NN/result.json | optional | run_experiment.py:1501,1507,1513-1516 (runner refusals, analysis errors, cluster gate and invalid results) plus the analysis's own not_estimable or not_run reason | null |
| `songs` | E-NN/manifest.json | required | run_experiment.py:1437 (`manifest` always writes the songs block) | n/a |
| the selfcheck preflight's `--version --json` keys | CLI stdout | required (all six) | src/core/build_provenance.cpp:53-59 (`BuildProvenance::toJson` writes compiler, fpMode, buildType, engineVersion, sourceCommit and qt on every path) | classed in MG-908's census; unchanged here |

A missing result.json or manifest.json is not a missing key. It keeps evidence.py's record: status failed, reason
"runner exit N" or "runner timeout". The equivalence report lists every old silent default (`(res or {}).get(...)`,
`(man or {}).get("songs")`) with its class.

## Record identity (rule 5.3), declared before merge in the path map

- Volatile fields: run.log line timestamps (clock time), runner durations (none written), process ids (none
  written), host (none written).
- Code-identity fields: the target is none in plan.json, journal.jsonl, summary.json and manifest.json, because
  RUNNER_VERSION and the scripts hash are unchanged in the same checkout. The only candidate is runner.log's stderr
  part (diagnostic text of the Python runner versus the C++ runner). If it differs, it is declared, together with its
  propagation into the journal output hash of E-NN/runner.log and into the bundle's environment part (runner.log is
  not in the content root). Every other difference returns the group.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; evidence.py stays only as the oracle until MG-964 |
| II Offline, deterministic | pass: no network; fixed `--clock` in tests; outputs byte-equal and repeatable |
| III Modular, safe integrations | pass: child processes only through the proc helper; secret-like refusal (MG-908) applies to every option |
| IV Verified MIDI correctness | n/a (songs are kept by the entry runner, MG-951) |
| V Test-first, evidence | pass: oracle comparison on D/S/P inputs, planted failure cases, kill-point census on both tools |
| VI Honest quality | pass: a missing required key is a technical failure, never a silent default; OK lines only on ok outcomes |
| VII Provenance, license | pass: repository-relative paths only; no copied content |

Post-design re-check: pass. There are no new dependencies, and the core stays Qt-free (the mg_evidence link guard).

## Project Structure

### Documentation (this feature)

```text
specs/950-mg-950-mg-evidence-run-all-journal/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/run-all-cli.md
├── equivalence.md          # written at implement: inputs, classes, per-field verdicts, planted cases
└── checklists/
```

### Source Code

```text
tools/evidence/
├── journal.h / .cpp         # Journal, stage_inputs, outputs_of, atomic_write, kill-point hook
├── runall.h / .cpp          # plan, run_all, entry status, summary, outcome rule
└── runall_commands.cpp      # registers `run-all` (options, usage rules, exits)
docs/cli/schema/
└── evidence-run-all.schema.json    # plan (evidence_plan.v1), summary (evidence_summary.v1), resume.v1 envelopes
tests/evidence/runall/
└── run_all.cmake            # evidence.r7_run_all: dry-run plan of the 42 entries, planted 42-entry root, planted cases
tests/r6/pipeline/
├── orchestrator/pipeline_plant.py   # + mirror-registry plant (synthetic rows for the 42 ids, stand-in analyses)
└── resume/resume_common.py          # + --tool python|evidence switch (default python; the CTests run both)
tests/evidence/CMakeLists.txt        # registers evidence.r7_run_all inside if(TARGET midigenesis_ws)
tools/evidence/bundle.cpp            # (MG-910) + optional kill-point callback firing `bundle:mid`, inert by default
docs/lab/round6/experiments-path-map.md                      # + run-all rows and the declared 5.3 fields
docs/lab/engineering/rounds/round7/equivalence/orchestration.md  # run-all part of the orchestration section (MG-960 consolidates)
tests/r6/experiments.cmake           # passes --evidence $<TARGET_FILE:mg_evidence> to the two journal CTests
```

**Structure Decision**: one source file each for the journal, the driver and the registration, as in MG-908. The
journal is separate so that MG-971's harness conversion and MG-953's clean room can link it alone.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| The entry runner is a child process of the same executable | process isolation and kill semantics equal to evidence.py's subprocess runner; the kill-point census needs one process tree | an in-process call would let an entry crash end the driver, and the census would differ |
| MG-910 bundle writer used although MG-910 is not a listed predecessor | the bundle stage is part of run-all's journal (stage 4) | re-porting the bundle writer would duplicate MG-910 |
