# Implementation Plan: MG-142 CI and XSD closure

**Branch**: `main` (spec dir `142-mg-142-ci-and-xsd-closure`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

1. Keep `.github/workflows/windows-ci.yml` on windows-2022 / Qt 6.8.3 (compatibility floor) with
   `--output-on-failure` and a failure-only per-function `test_studio` diagnosis step.
2. Read the diagnosis from the next hosted run, identify the Qt 6.8 vs 6.11 difference behind the
   runner-only `test_studio` failure, and fix code or test without skipping/weakening assertions.
3. Add `scripts/ci_evidence.py` (stdlib + `gh` CLI): `record --run <id> --commit <sha>` fetches
   `gh run view <id> --json databaseId,headSha,status,conclusion,workflowName,url,jobs` (or reads
   `--from-json FILE` for tests) and writes `.autonomy/evidence/MG-142/ci-run-<id>.json`; refuses
   in-progress, cancelled, failed and commit-mismatched runs (exit 1).
4. Record the real-validation sub-gate: CI = pass with the evidence file; MusicXML XSD = blocked with
   owner action. MG-008 and MG-102 historical records untouched (baseline check).

## Technical Context

**Language/Version**: C++20/MSVC (fix), Python 3.12 stdlib (recorder), GitHub Actions YAML

**Primary Dependencies**: `gh` CLI (owner-authenticated) for fetching run metadata; no secrets in CI

**Storage**: `.autonomy/evidence/MG-142/ci-run-<id>.json`

**Testing**: `tests/scripts/test_ci_evidence.py` (fixtures for success, in-progress, failure, cancelled, mismatch); hosted CI run as real validation

**Target Platform**: Windows 11 x64 locally; windows-2022 hosted runner

**Project Type**: governance tooling + CI configuration + targeted fix

**Performance Goals**: n/a

**Constraints**: no downloads of the MusicXML XSD; no Qt bump to hide failures

**Scale/Scope**: 1 workflow, 1 script, 1 test file, fix TBD from diagnosis

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows | hosted runner is native Windows MSVC x64 | PASS |
| V Evidence | real run recorded with run id/commit/conclusion; mocks never count | PASS |
| VI Honest results | XSD validation stays blocked; no schema-validity claim | PASS |
| VII Provenance | no unapproved schema download | PASS |

Post-design re-check: PASS.

## Project Structure

```text
.github/workflows/windows-ci.yml
scripts/ci_evidence.py, tests/scripts/test_ci_evidence.py, tests/CMakeLists.txt (governance.ci_evidence)
<fix location determined by the diagnosis>
```

**Structure Decision**: governance tooling next to `ledger.py`/`baseline_check.py`.

## Complexity Tracking

No violations.
