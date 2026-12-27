# Implementation Plan: Run provenance check against the frozen plan and registration

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New `mg_evidence provenance-check --attempts ATTEMPTS.jsonl --plan PLAN.json --registration REG.json
[--wire-log WIRE.jsonl] --out REPORT.json` in a new file `tools/evidence/provenance_check.cpp` (added to the
`mg_evidence_lib` source list in `tools/evidence/CMakeLists.txt` with an `# MG-1833` comment), registered as a
`Command` like `backend-check` (cli_backend_check.cpp:224). It reads the four inputs only, builds each recorded call's
command line exactly as the operator does (op_verbs.cpp:207-218: program, "studio", args), compares count, order,
command lines and exits with the plan steps, the timeout argument with the registration, and each wire-log call's
requested model, served model and effort with the registration, then writes `mg.evidence.provenance/1` to `--out`.
Exit 0 pass, 5 `not_run` `provenance_mismatch` (report written first), 7 malformed input (no report).

## Technical Context

**Language/Version**: C++20 (tools; mg_evidence links mg_core only, no Qt)
**Primary Dependencies**: mg_evidence command framework, `mg::Json`, existing secret-like detection (`secretLike`,
`tools/evidence/secret.h:16`)
**Storage**: one report file at `--out`
**Testing**: `tests/evidence/provenance/provenance.cmake` (cmake -P script running mg_evidence on synthetic fixtures in
`tests/evidence/provenance/fixtures/`), included from `tests/evidence/CMakeLists.txt`; test `evidence.provenance_check`
(proposed; the ledger names none), LABELS evidence
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: CLI tool (mg_evidence)
**Performance Goals**: linear in calls; under 1 s on fixtures
**Constraints**: read-only; no program start, network, credential or environment read; secret-like values never printed
**Scale/Scope**: about 2-3 h

## Constitution Check

- C++ tooling, no new Python. PASS
- Offline: no provider, no program start. PASS
- Evidence records read only; holdout never read (fixtures are synthetic). PASS
- Qt-free: mg_evidence has no Qt. PASS
- Song kinds: not applicable (run records). PASS

## Project Structure

```text
specs/1833-mg-1833-song-workspace-operator-guard-part-2/  plan.md, research.md, data-model.md, quickstart.md, contracts/provenance-check.md, tasks.md
tools/evidence/provenance_check.cpp
tools/evidence/CMakeLists.txt                (one source line)
tests/evidence/provenance/provenance.cmake
tests/evidence/provenance/fixtures/          (match + 7 drift + no-wire-log + malformed)
tests/evidence/CMakeLists.txt                (one include line)
```

## Complexity Tracking

None.
