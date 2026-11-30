# Implementation Plan: MG-144 Security threat model

**Branch**: `main` (spec dir `144-mg-144-security-threat-model`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`docs/security/threat-register.json` holds ≥ 20 STRIDE entries across the FR-001 areas; each mitigation
is `implemented` with CTest names or `planned` with a future MG id. `scripts/threat_check.py` (stdlib,
`python -I`) validates the register, resolves test names against the build definitions (explicit
`add_test(NAME ...)` plus globbed QtTest stems `tests/{unit,qt,gui}/test_*.cpp`), regenerates/verifies
`docs/security/threat-model.md`, and runs the surface policy over tool/orchestration/provider code
(command shells, process launches outside a justified allowlist, raw sockets). Tests in
`tests/scripts/test_threat_check.py`; CTest `governance.threat_model` + `governance.threat_model_negative`.

## Technical Context

**Language/Version**: Python 3.12 stdlib; JSON; Markdown

**Primary Dependencies**: none

**Storage**: `docs/security/threat-register.json`, `docs/security/threat-model.md`

**Testing**: unittest via CTest in every preset

**Target Platform**: Windows 11 x64

**Project Type**: governance tooling

**Performance Goals**: < 5 s

**Constraints**: no protection claimed without a cited, registered test

**Scale/Scope**: ~25 threats, ~8 scanned directories

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| VI Honest claims | implemented mitigations must cite existing tests; planned ones name the feature | PASS |
| VII Privacy | secrets/logging threats registered | PASS |
| V Test-first | negative tests first | PASS (planned) |

Post-design re-check: PASS.

## Project Structure

```text
docs/security/threat-register.json, docs/security/threat-model.md (generated)
scripts/threat_check.py, tests/scripts/test_threat_check.py, tests/CMakeLists.txt
docs/security.md (link to the threat model)
```

**Structure Decision**: governance tooling beside other `governance.*` checks.

## Complexity Tracking

No violations.
