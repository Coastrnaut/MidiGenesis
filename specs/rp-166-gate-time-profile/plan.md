# Implementation Plan: RP-166 Gate-time and CI profile

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-166-gate-time-profile/spec.md`

## Summary

Read-only measurement study. One stdlib Python script parses the run-gates.ps1 manifests and ctest step logs in the shared checkout's `.autonomy/evidence`, reads RUN_SERIAL markers from the test CMake files in this worktree, and summarizes windows-ci runs from read-only `gh` JSON saved to the scratchpad. It prints Markdown tables with a source column. The report `docs/lab/eng-support/gate-time-profile.md` combines those tables with at least 5 ranked proposals.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`
**Primary Dependencies**: none; `gh` CLI (read-only) and `git log` (read-only) as data sources
**Storage**: inputs are files (manifest.json, *.log, CMakeLists.txt, gh JSON); output one Markdown report
**Testing**: quickstart re-run reproduces identical tables (SC-004); `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not run because the release build tree of this worktree is absent and the feature touches no governed file; the docs checks are run by the lead gate
**Target Platform**: Windows 11, Git Bash / PowerShell
**Project Type**: research measurement (docs-only)
**Performance Goals**: script completes in under 1 minute on ~70 manifests and ~60 ctest logs
**Constraints**: no writes to C:\GIT\MidiGenesis; no builds, gates, provider or network calls except read-only `gh`; no product files; no MG ids
**Scale/Scope**: ~67 manifests, ~100 CI runs

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: no toolchain change; measurement only |
| II Offline core | Pass: no core or network change; `gh` read-only queries by research tooling only |
| V Test-first, evidence-backed | Pass: every number cites a manifest, log or run id; re-runnable script |
| VI Honest measurable quality | Pass: limits (contention, incremental builds) stated; flaky tiers labelled candidates, not confirmed |
| VII Provenance/privacy | Pass: no credentials read (claude-api.txt, openalex_key never opened); gh output kept in scratchpad, only run ids and durations in the report |
| Research boundary (CLAUDE.md) | Pass: no src/, CMake, presets, tests, scripts/ edits; proposals go to engineering as backlog |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-166-gate-time-profile/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/report-contract.md
└── checklists/requirements.md, profile-quality.md
```

### Outputs

```text
docs/lab/eng-support/
├── gate-time-profile.md
└── tools/rp166_gate_profile.py
```

**Structure Decision**: single script with sections (manifests, ctest, serial, flaky, CI) so one command regenerates all tables.

## Complexity Tracking

None.
