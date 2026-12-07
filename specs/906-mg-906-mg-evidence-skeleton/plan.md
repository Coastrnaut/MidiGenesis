# Implementation Plan: `mg_evidence` tool skeleton (MG-906)

**Branch**: `feat/mg-906-909-evidence-core` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

A new tooling executable `mg_evidence` (tools/evidence) with a small library `mg_evidence_lib` that later G1, G2, G6 and
OA-OD features extend. The library holds the command table (name, summary, schema id, handler), the
`mg.evidence.cli/1` envelope and the R6-061 exit table, a Python-compatible JSON writer over mg_core's `mg::Json`
(forms `pretty`, `compact`, `compact-ascii`, Python float `repr`), file helpers (bytes, LF-normalised sha256, atomic
write) and a process helper that runs git and other programs through the existing tooling process helper of mg_ledger
(`mgledger::runGit`/`runProgram`, no new shell-launch site). The first commands are `--help [--json]`, `--version
--json` and the sample command `canon`. The configure-time guard `mg_assert_qt_free(mg_evidence)` runs on the target;
`governance.r7_evidence_no_qt` proves the guard on the real target and on planted Qt and network targets in script mode.
`evidence.r7_skeleton` checks the help listing, envelope, exit codes and the canonical forms against hand-written
expected files.

## Technical Context

**Language/Version**: C++20 (MSVC via the CMake presets; portable standard C++ only); CMake 3.25 script mode for tests
**Primary Dependencies**: mg_core (`mg::Json`, `mg::core::sha256Hex`), mg_ledger_lib (process helper only; links nothing)
**Storage**: none (stdout; files only where a command is told to write)
**Testing**: CTest `evidence.r7_skeleton` (cmake -P script driving the binary on planted fixtures under
tests/evidence/skeleton/), `governance.r7_evidence_no_qt` (cmake -P script on the guard module)
**Target Platform**: Windows x64 (primary); portable code so Linux (L1-L4) builds it unchanged
**Project Type**: repository tooling CLI
**Performance Goals**: each skeleton command under 1 s
**Constraints**: no Qt, no network library, no Windows-only header or call in tools/evidence (tooling-portable check);
deterministic output, LF only; never installed
**Scale/Scope**: about 600 lines C++, 150 lines CMake tests, two schema files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++20 and CMake presets; no Python added |
| II Offline, deterministic | pass: no network; output byte-identical on repeat; no clock, host or path in results |
| III Modular, safe integrations | pass: separate tool, links mg_core and the tooling process helper only |
| IV Verified MIDI correctness | n/a: no MIDI handling |
| V Test-first, evidence | pass: two named CTests with planted fixtures and hand-written expected bytes |
| VI Honest quality | pass: no claims; guard test shows the refusal on planted targets |
| VII Provenance, license | pass: MIT unchanged; no copied content |

Post-design re-check: pass (no new dependency beyond the two named libraries).

## Project Structure

```text
tools/evidence/
├── CMakeLists.txt        # mg_evidence_lib, mg_evidence, deferred mg_assert_qt_free(mg_evidence)
├── main.cpp              # argv -> cli::run
├── cli.h / cli.cpp       # command table, envelope, exit table, option parsing, help
├── canonjson.h / canonjson.cpp # Python-compatible writer and parser (three forms, float repr)
├── canon.cpp             # the sample command `canon`
├── files.h / files.cpp   # bytes, sha256 (raw, LF), atomic write, relative paths
└── proc.h / proc.cpp  # git and program runs through mgledger::runGit/runProgram ("process.h" is mg_ledger_lib's header)
docs/cli/schema/
├── evidence-envelope.schema.json   # mg.evidence.cli/1
└── evidence-help.schema.json       # help result
tests/evidence/
├── CMakeLists.txt        # included from tests/CMakeLists.txt
├── skeleton/             # canon fixtures and expected bytes per form, skeleton.cmake
└── no_qt.cmake           # guard proof on planted targets
```

**Structure Decision**: tools/evidence mirrors tools/ledger (library plus thin main) so later features add files to the
same library; tests live in a new tests/evidence/ folder with the `evidence.` CTest prefix and an `evidence` label.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Links mg_ledger_lib besides mg_core | reuse the one allowlisted shell-launch site for git and programs | a second popen site in tools/evidence would need a new tooling-portable allowlist entry and duplicate the quoting rules |
