# Implementation Plan: `mg_evidence registry`, `selfcheck` and `transcript verify` (MG-908)

**Branch**: `feat/mg-906-909-evidence-core` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

These commands are ports into the MG-906 tool. Each one equals its Python oracle on every case:

- **Registry** (`registry check|write|order|reuse-key`): ports evidence.py `index`, `generate`, `load_registry`,
  `check`, `order`, `current_key` and `reuse_check`, together with the freeze.py helpers they use (`read_text_lf`,
  `entry_texts`, `sha256_text`) and the runner's `scripts_sha256`.
- **Selfcheck** (`selfcheck RUN`): ports `preflight`, `postflight` and `selfcheck_doc`. The outbound probe runs the
  probe command under `mg_repo_check offline-probe watch --allow-loopback --`, started as a separate program, so
  mg_evidence links no network library.
- **Transcript verify** (`transcript verify`): ports studio.py `op verify` (version 1 chain, version 0 structure) and
  the JSON-Schema subset `schema_problem`/`value_problem`.
- **Secret-like refusal**: the studio.py `secret_like` rule runs in `runCli` before dispatch, for every command.

The tests compare mg_evidence with a short Python oracle script on the repository's own registry, on planted
registry edits, on planted and real-shaped run folders, and on recorded dev sessions with their tamper copies.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode tests, plus one Python
oracle script (`python -I`).
**Primary Dependencies**: mg_evidence_lib (MG-906 canonjson, files, proc, cli; MG-907 refusals), mg_core `mg::Json`.
The observer is the mg_repo_check executable, run as a program and not linked.
**Storage**:
- `registry write`: the registry file.
- `selfcheck`: RUN/selfcheck.json and RUN/selfcheck-probe.json.
- Nothing else is written.
**Testing**: `evidence.r7_registry`, `evidence.r7_selfcheck` and `evidence.r7_transcript`, all under
tests/evidence/registry/.
**Target Platform**: Windows x64. Portable code, with one `_WIN32` branch for the child-environment helper
(`_putenv_s`/`setenv`).
**Project Type**: repository tooling CLI.
**Performance Goals**: registry commands under 2 s. selfcheck is bounded by the probe run (120 s timeout).
**Constraints**:
- Outputs are byte-equal to Python's (pretty form for written files).
- No network library. No registered mode in tests. No holdout.
- Regular expressions use std::regex (ECMAScript), applied line by line where Python uses `re.M`.
**Scale/Scope**: about 1200 lines of C++, three CMake tests, one oracle script, three schema files.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++; the Python oracle exists only until R (MG-962..965) |
| II Offline, deterministic | pass: the outbound probe is the repository's own observer; outputs byte-equal and repeatable |
| III Modular, safe integrations | pass: secret-like refusal before dispatch; no network library linked |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: oracle comparison on every planted defect and tamper case; condition 9 real-shaped inputs |
| VI Honest quality | pass: an observer failure fails outbound_probe, never a silent pass |
| VII Provenance, license | pass: no copied content |

## Project Structure

```text
tools/evidence/
├── experiments.h / .cpp   # freeze.py helpers: read_text_lf, entry_texts, sha256_text, Index rows, scripts_sha256
├── registry.h / .cpp      # generate, load, check, order, current_key, reuse_check
├── selfcheck.cpp          # preflight, postflight, observer start, selfcheck.json
├── transcript.cpp         # op verify (v1 chain, v0 structure) and the schema subset
├── secret.h / .cpp        # secret_like (called from cli.cpp runCli)
└── registry_commands.cpp  # registers registry check|write|order|reuse-key, selfcheck, transcript verify
docs/cli/schema/
├── evidence-registry.schema.json     # results of registry check|order|reuse-key (reproduced Python schemas named)
├── evidence-selfcheck.schema.json    # midigenesis.r6.selfcheck.v1 as written by both
└── evidence-transcript.schema.json   # the op verify verdict
tests/evidence/registry/
├── oracle.py              # python -I: evidence.py / studio.py results as canonical JSON
├── registry.cmake         # evidence.r7_registry
├── selfcheck.cmake        # evidence.r7_selfcheck
├── transcript.cmake       # evidence.r7_transcript
└── keys.txt               # condition 9 key list
```

**Structure Decision**: One source file per ported Python area. The secret rule is a separate unit called from
`runCli`, so every command, present or future, is covered.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Child environment helper with a `_WIN32` branch (`_putenv_s`/`setenv`) | the runner's `qt_path_env` puts the slot build's Qt bin on PATH for `--version --json`; equality on slot builds needs the same | linking Qt or copying DLLs changes the build; skipping it makes dev selfcheck differ from Python |
| Observer differs from Python's poller (owner-pid sampling, no bound-only sweep) | mg_evidence must not link a network library (MG-906 guard) | porting the poller would put iphlpapi/ws2_32 in the link closure |
