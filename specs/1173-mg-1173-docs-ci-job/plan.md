# Implementation Plan: Docs CI job

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1173-mg-1173-docs-ci-job`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1173-mg-1173-docs-ci-job/spec.md`

**Parked**: starts only after rc.2 and the owner's unpark. Nothing here is implemented before then.

## Summary

Add one separate workflow `.github/workflows/docs-ci.yml` (Linux runner) that runs the MG-1172 docs command:
`check-lock`, a compiler-free `build` with warnings as errors, the MG-1171 metamodel rule check, an offline internal
reference check, an input allowlist check, the new read-only `independence` step and the budget measures. Add the
plain lists `inputs.txt`, `independence-scan.txt`, `independence-words.txt` and `independence-allowed.txt` under
`manual/_env/`, planted fixtures under `manual/_env/fixtures/ci/`, a non-required external link audit job, and
`manual/**` to the ignored paths of the three product workflows. No CMake file, CTest test, preset or gate step changes.

## Technical Context

**Language/Version**: Python (MG-1172 pinned minor) inside the docs exception; GitHub Actions workflow YAML

**Primary Dependencies**: MG-1171 (metamodel and rule check), MG-1172 (lock, docs command, `build/docs-env/`)

**Storage**: `.github/workflows/docs-ci.yml`; `manual/_env/{inputs.txt, independence-scan.txt, independence-words.txt,
independence-allowed.txt}`; `manual/_env/fixtures/ci/`; job summary and run log for measures

**Testing**: the planted fixtures of FR-007 run by the docs job itself (each expected to fail its check); never CTest

**Target Platform**: GitHub-hosted Linux runner for the docs job; product jobs unchanged apart from the ignored path

**Project Type**: CI job plus read-only checks

**Performance Goals**: budgets of FR-008 (cold at most 120 s at 2,000 records, 300 s at 10,000; warm at most 30 s; peak
at most 2 GiB), reported not enforced

**Constraints**: FR-009 (no product build, CTest, provider, run trees, holdout, ledger writes, product CI scheduling);
FR-010 (no product job or gate depends on the docs job); no regular expressions in the checks

**Scale/Scope**: about 4 plain list files, 5 planted fixtures, 1 workflow file, 3 one-line workflow edits

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs Python only; product CI untouched apart from one ignored path |
| II Local-first, offline | PASS | required job checks only internal references offline; external links in a separate audit |
| V Test-first evidence | PASS | 5 planted fixtures fail first |
| VI Honest measurement | PASS | budgets measured and reported, never assumed |
| VII Provenance and privacy | PASS | input allowlist refuses out/, .claude/, holdout and credentials |

## Project Structure

```text
specs/1173-mg-1173-docs-ci-job/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/docs-ci.md
└── tasks.md

.github/workflows/docs-ci.yml                 (new: docs job and the non-required link audit job)
.github/workflows/{windows,linux,macos}-ci.yml (adds manual/** to the ignored paths only)
manual/_env/docs.py                           (adds steps: rules, refs, inputs, independence, synth, measure)
manual/_env/{inputs.txt, independence-scan.txt, independence-words.txt, independence-allowed.txt}
manual/_env/fixtures/ci/{product-reads-manual/, gate-runs-docs/, page-outside-allowlist/, broken-ref/, metamodel-break/}
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/docs-ci.md](contracts/docs-ci.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
