# Implementation Plan: `mg_evidence op plan/run/studio/status` (MG-956)

**Branch**: `feat/mg-956-959-orchestration-3` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/956-mg-956-mg-evidence-op-plan-run/spec.md`

## Summary

Port studio.py's operator dispatcher, argv template table, option parsing, session paths and anchors, child start,
version records, catalog lookup and parameter checks, and the verbs plan, run, studio and status into the evidence
tool as `mg_evidence op <verb> ...`. The `op` command takes its words raw (a new raw hook in the command table), runs
its own secret-like check first, and prints studio.py's mg.r6.operator/0 document byte for byte (a new Python default
JSON form: sorted keys, separators ", " and ": ", ASCII escapes). Children start through `mg_evidence_poll exec` (the
OA launch helper: timeout, environment, working folder) with the Qt bin folder first on PATH. The transcript writer is
MG-957's and lives in the same op files (pipelined). Equivalence: tests/r6/r7/op_check.py runs studio.py and the
evidence tool side by side on the planted runner root and dev sessions (CTest evidence.r7_op_plan).

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on the Linux and macOS development platforms)

**Primary Dependencies**: mg_core (mg::Json, sha256 through files.h), mg_ledger_lib (process helper), the existing
mg_evidence helpers (canonjson, files, secret, proc, transcript, run_state resolvePath/samePath/nativeString) and
mg_evidence_poll (`exec --spec`)

**Storage**: session folders on disk (`<sessions>/<name>/`), see data-model.md

**Testing**: CTest `evidence.r7_op_plan` (Python test harness tests/r6/r7/op_check.py, the oracle studio.py)

**Target Platform**: Windows x64 (runs of record), Linux and macOS (development)

**Project Type**: command-line repository tooling

**Performance Goals**: none beyond studio.py's (one child at a time, 900 s child timeout)

**Constraints**: Qt-free, network-free (mg_evidence link guard); argv lists only, no shell; byte-identical output and
records to studio.py; no home-directory paths in records; warnings as errors (no C4127/C4702)

**Scale/Scope**: about 900 lines of C++ for MG-956 (dispatcher, session, child, verbs), shared with MG-957..959

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains (Windows of record) | Pass: CMake target in tools/evidence; Windows binary behaviour identical to studio.py; Linux/macOS through std::filesystem and the poller's platform layer. |
| II. Local-first, offline, deterministic core | Pass: no network; mg_core stays Qt-free; the tool is outside mg_core and guarded by mg_assert_qt_free. |
| III. Modular engines, safe integrations | Pass: no provider is selected; the operator starts only the studio programs and the runner. |
| V. Test-first, evidence-backed | Pass: CTest compares against the oracle on allowed inputs only; planted failing case included. |
| VI. Honest, measurable quality | Pass: declared differences (timeout bytes) are listed, not hidden. |
| VII. Provenance, privacy, license | Pass: anchors keep home paths out; secret-like arguments refused before any child and never recorded. |

No violations.

## Project Structure

### Documentation (this feature)

```text
specs/956-mg-956-mg-evidence-op-plan-run/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/op-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/
├── op.h              # OpError, Session, templates, child start, transcript writer API (shared by MG-956..959)
├── op_session.cpp    # options, Session (paths, anchors, expand), repo root, Python interpreter, files helpers
├── op_child.cpp      # qt_env, fill, runChild (poller exec), blobs/inputs/scratch state, version records, presets
├── op_verbs.cpp      # dispatcher (runOp), secret check, rejection recording, catalog checks, plan/run/studio/status
├── cli.h / cli.cpp   # Command::raw hook: words passed unparsed, before the general secret check (2 small edits)
├── canonjson.*       # Form::Spaced (Python json.dumps(sort_keys=True) default separators)
├── commands.cpp      # registers op::opCommand()
└── CMakeLists.txt    # the op sources
tests/r6/r7/op_check.py           # old-vs-new harness (cases plan, transcript, replay, new-experiment)
tests/evidence/CMakeLists.txt     # evidence.r7_op_plan (registered where midigenesis_ws and Python exist)
```

**Structure Decision**: one op module in tools/evidence, split by concern, reusing the OA launch helper rather than
copying it; one Python harness for the four OC tests, following OA's tests/r6/r7 checks.

## Research condition 10: keys the operator reads from other programs

| Source | Key | Class | Default kept | Emitter |
|---|---|---|---|---|
| studio `studio --help --json` | `result` (object) | required | refusal `op.io.catalog` (exit 3) | src/cli/studio_core.cpp:997 |
| catalog entry | `commands[].words`, `id` | required (lookup) | absent `commands`: no command matches (`op.usage.unknown_request`) | src/cli/studio_catalog.cpp:96-99 |
| catalog entry | `params_schema` (`properties`, `required`, `additionalProperties`, `type`, `enum`, `pattern`, `minLength`, `maxLength`) | optional | absent: no check | src/cli/studio_catalog.cpp:102 |
| `--version --json` (last line) | `sourceCommit`, `buildType`, `compiler` | optional | null | src/core/build_provenance.cpp:54-58 |
| studio envelope | `revision`, `content_hash` | optional (string only) | null | src/cli/studio_core.cpp:999-1005, 484-485 |
| runner attempts.jsonl `kind: call` | `program`, `config`, `args`, `exit` | required | KeyError: internal exit 1 (`op.internal`), as studio.py | scripts/experiments/run_experiment.py:526 |
| runner result.json | `outcome` | optional | null | scripts/experiments/run_experiment.py (Run.finish) |
| CMakeCache.txt | `Qt6_DIR` | optional | PATH unchanged | CMake |
| CMakePresets.json | `configurePresets[].binaryDir`, `name` | optional | preset null | CMakePresets.json |

## Research condition 5: raises on the ported paths

Every studio.py `OpError` keeps its EXIT key and code (contracts/op-cli.md). An unexpected exception is exit 1
`op.internal` with the exception text, as studio.py's catch-all. A child that cannot start is `op.io.no_binary` (exit
3). A child timeout is exit null in the record (declared difference: empty stdout/stderr bytes).

## Path map (rule 5.3)

| Old path | New command | Tests | Code-identity fields |
|---|---|---|---|
| `python -I scripts/experiments/studio.py op plan\|run\|studio\|status` | `mg_evidence op plan\|run\|studio\|status` | evidence.r7_op_plan | none (wrapper_version unchanged) |

## Complexity Tracking

None.
