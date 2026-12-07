# Implementation Plan: `mg_evidence run --entry`: the runner Context, run folder, checks and song keeping (MG-951)

**Branch**: `feat/mg-950-952-orchestration-1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

The run_experiment.py runner path moves into the evidence tool. The analysis stays Python.

- **`mg_evidence run --entry Exx`**. It ports, from run_experiment.py:
  - `main`: options, mode, output folder and the never-re-run refusal;
  - `Run.__init__`: run folder, seeds, binaries and fixture manifest;
  - the seven checks, through the MG-915 preflight library;
  - `analyze` (start of the analysis step);
  - `check_cluster_counts` and `validate`, through the MG-915 result check library;
  - `manifest` (the document), and the `finish` core (result.json and the exit code).
  MG-952 completes the finish (rendering, manifest.json write, evidence-dir copy, outcome line).
- **`mg_evidence run step <kind>`**. It ports the Context methods the analysis calls: studio, workspace_import, mcp,
  legacy, keep_song, song_path, exclude, log and recorded, together with `_record`, `_keep_outputs`, read_recorded and
  call_log_difference (MG-909). Each step is one short process. It reads and appends the run folder's files
  (attempts.jsonl, recorded/index.jsonl, songs/index.csv, .mg-run/state.json) in the analysis's order.
- **`run_experiment.py analysis-step --state FILE`**. This is a new subcommand; the old runner path is unchanged. It
  builds `ForwardingContext`, which has the Context's attributes, and methods that write a call file and run
  `mg_evidence run step ...`, raising RuntimeError or ValueError where the step reports them. It then loads the
  analysis module exactly as Run.analyze does, and writes .mg-run/analysis.json.
- **`mg_evidence run --entry docs/lab/experiments/<name>/prereg.md`**. A port of entry_main.

Equivalence:
- Both runners run the wave 1 entries (E02, E06, E17, E29, E59) in dry mode on a planted root whose registered song
  folders hold synthetic songs (S), with the development fixtures (D). The comparison uses `mg_evidence equiv`.
- Planted faults (P) cover each preflight check, each result rule, each recorded-input refusal, the call log, the
  routes and song keeping.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). One added subcommand in
scripts/experiments/run_experiment.py (python -I). CMake script-mode tests and one Python test.
**Primary Dependencies**:
- mg_evidence_lib: MG-906 canonjson, files, proc and cli; MG-907 equiv; MG-908 registry and experiments helpers;
  MG-915 preflight, result check and wording; MG-916 build record.
- mg_core `mg::Json`.
- The MG-915 poller executable `mg_evidence_poll`, run as a program and not linked.
**Storage**:
- The output folder: manifest.json, attempts.jsonl, deviations.md, result.json, result.md, raw.json (written by the
  analysis), recorded/, and the transient .mg-run/ (removed at the end).
- The songs run folder: out/experiments/E-NN/<stamp>[-n]/songs/.
- `--evidence-dir` (MG-952).
**Testing**:
- `evidence.r7_run_entry` (new, tests/evidence/run/run_entry.cmake): run folders old vs new, O3 planted faults, O10
  planted faults, the research-experiment form.
- `research.r7_runner_context` (new, tests/r6/r7/test_runner_context.py): the forwarding context's attributes and
  methods against the Python Context on a planted dry run, and the exception mapping.
**Target Platform**: Windows x64 for runs of record; portable code that the Linux presets build. The Qt path
environment helper keeps MG-908's single `_WIN32` branch.
**Project Type**: repository tooling CLI plus the retained Python analysis step.
**Performance Goals**: at most 0.3 s of step overhead per studio call. E06 makes about 4000 calls, so the overhead is
under 20 minutes, against a run that takes hours.
**Constraints**:
- Byte-equal run files. JSON lines use Python's `json.dumps(..., sort_keys=True)` form with ", " and ": " separators;
  result.json and manifest.json use `write_json`'s form.
- No network library; the poller is a separate program.
- No registered mode on registered inputs; no R6-004 songs in the comparison runs; no holdout.
**Scale/Scope**: about 1400 lines of C++, 120 lines of Python (forwarding context and step entry), two tests and one
schema file.

## Research condition 10 census (keys the tool reads from studio output)

| key | read by | class | emitter citation | old default kept |
|---|---|---|---|---|
| envelope `ok` | studio, setup | required | src/cli/studio_core.cpp:469 (emit), :967 (executeRequest); src/cli_ws/ws_cli.cpp:133 (refuse), :730 (import success) | n/a: a JSON envelope without `ok` is a technical failure, exit 5 |
| envelope `error.code` | studio, setup | optional | studio_core.cpp:470-474 (only when the outcome has an error) | null |
| MCP `result` | mcp | optional | src/mcp/server.cpp:294,318,351 (absent on protocol errors, src/mcp/protocol.cpp:134-140) | {} |
| MCP `result.isError` | mcp | required when `result` is present | server.cpp:295,319,354 | n/a |
| MCP `result.content[].text` | mcp | optional | server.cpp:294,318,351 (content items) | "" |
| MCP `result.structuredContent` | mcp | optional | server.cpp:353 (only when not isError) | null |
| MCP `error.message` | mcp | required when `error` is present | src/mcp/protocol.cpp:137 | n/a |
| `--version --json` compiler, fpMode, buildType, engineVersion, sourceCommit, qt | manifest provenance (dry) | required | src/core/build_provenance.cpp:53-59 | n/a (the dry-run description through MG-915 records them) |

A non-JSON stdout, an empty stdout or a timeout means there is no document, not a missing key. These keep the Python
record (ok null, error_code null, envelope_sha256 of the bytes or null). The equivalence report lists each old silent
default (`(envelope or {}).get("ok")`, `.get("error") or {}`, `r.get("isError")`, `msg["error"].get("message", "")`,
`v0.get(...)`) with its class.

## Record identity (rule 5.3), declared in the path map before merge

- Volatile: started_utc and ended_utc when no `--clock` is given (tests always give one).
- Code identity: the target is none. RUNNER_VERSION, the scripts hash (scripts_r6_sha256, which covers
  scripts/experiments/** including run_experiment.py itself) and every other manifest field are the same in the same
  checkout. One limit: the old and new runs in one comparison run in the same tree, so the scripts hash is equal by
  construction. A difference would show only across commits, and that is MG-953's concern.
- The transient .mg-run/ is removed before the run ends, so the file lists are equal.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; the Python left is the analysis step, which the owner rule keeps |
| II Offline, deterministic | pass: no network library; poller out of process; fixed clock in tests |
| III Modular, safe integrations | pass: the program allow-list; MCP grants recorded as given; secret refusal on argv; requests on stdin |
| IV Verified MIDI correctness | pass: kept songs are byte copies listed with sha256 |
| V Test-first, evidence | pass: old-vs-new on S/D/P inputs; planted faults for O3 and O10; condition 9 real-shaped captures from the slot studio |
| VI Honest quality | pass: a missing required key is a technical failure; an analysis-step failure is never reported as an outcome |
| VII Provenance, license | pass: repository-relative paths; no home paths; no copied songs |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/951-mg-951-mg-evidence-run-entry-context/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/run-entry-cli.md
├── equivalence.md          # written at implement
└── checklists/
```

### Source Code

```text
tools/evidence/
├── run.h / run.cpp            # run --entry Exx: options, run folder, checks, analysis step start, validation, manifest, finish core
├── run_steps.cpp              # run step studio|setup|mcp|legacy|keep-song|song-path|exclude|note|recorded|declare
├── run_state.h / .cpp         # attempts.jsonl append (seq), recorded listing, songs index, .mg-run state
├── run_prereg.cpp             # run --entry .../prereg.md (entry_main)
└── run_commands.cpp           # registration of `run` and `run step`
scripts/experiments/run_experiment.py   # + analysis-step subcommand and ForwardingContext (old runner path unchanged)
docs/cli/schema/evidence-run.schema.json  # run result envelope, step answers, state and analysis report
tests/evidence/run/
├── run_entry.cmake            # evidence.r7_run_entry
└── plant_root.py              # planted root: wave 1 entries, synthetic songs (non-registered seeds), planted faults
tests/r6/r7/test_runner_context.py   # research.r7_runner_context
tests/evidence/CMakeLists.txt        # registers evidence.r7_run_entry inside if(TARGET midigenesis_ws)
tests/r6/experiments.cmake           # registers research.r7_runner_context inside if(TARGET mg_evidence AND TARGET midigenesis_ws)
docs/lab/round6/experiments-path-map.md                       # runner rows
docs/lab/engineering/rounds/round7/equivalence/orchestration.md   # runner part
```

**Structure Decision**: the run driver, the steps and the shared state are split so that MG-952 (rendering) and
MG-972 (runner harness conversion) touch disjoint files.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| A Python analysis step started by the C++ driver | the owner keeps the per-entry analysis as Python; the 42 analyses expect a context object | porting every analysis is the migration groups' work; an embedded interpreter would link Python into mg_evidence |
| One step process per studio call | no daemon; a kill leaves nothing running; state in files survives a crash | a long-lived step server adds a protocol and an orphan risk |
| New subcommand in run_experiment.py | the owner's few-files rule: no new Python file | a new module adds a file that MG-963 would fold back |
