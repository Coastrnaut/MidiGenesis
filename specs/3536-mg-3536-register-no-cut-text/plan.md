# Implementation Plan: The generated red-team register shows whole verdicts and titles

**Branch**: `feat/mg-3536-3537` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The change itself was made by research in its own generator on research/paper (7593af560, RP-650): the three cuts
(finding text at 160 characters, title at 90, verdict at 80 in the Markdown table) are removed, and a small `cell`
helper keeps a whole text on one table line. Engineering does not copy or re-implement research-owned files (lead
decision 2026-12-18). This feature verifies the delivery offline against the spec's acceptance criteria on a scratch
checkout of research/paper and records the result, so the lead can record MG-3536 from a gate whose revision
contains 7593af560.

## Technical Context

**Language/Version**: Python 3 (`python -I`), research-owned generator; no product code.
**Primary Dependencies**: none beyond the standard library.
**Storage**: generated files under docs/lab/paper on research/paper (not on engineering branches).
**Testing**: scratch comparison scripts outside the repository; research's own self-check
`docs/lab/paper/tools/test_integrate_redteam.py`; no registered CTest (Clarifications).
**Target Platform**: Windows dev machine, offline.
**Project Type**: verification and record.
**Performance Goals**: one generator run takes about 3.5 s.
**Constraints**: no network, no spend, no repository writes from the runs (the scratch checkout is restored with
`git checkout -- .` after each run); never touch out/r6-holdout.
**Scale/Scope**: 20 claims, 547 contrary entries.

## Constitution Check

- Qt-free core: untouched (no code). Pass.
- Tooling in C++/CMake, Python only in the named exceptions: nothing is added; the generator is research's
  paper-evidence Python; scratch helpers stay outside the repository and run with `python -I`. Pass.
- Research boundary: research owns the generator; engineering only verifies and records. Pass.
- Historical freezes: the counted outputs are byte-identical before and after (SC-004); the register is report only.
  Pass.
- Offline default: no outbound connection. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3536-mg-3536-register-no-cut-text/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md      # commands and the recorded result
├── checklists/
├── tasks.md
└── analysis.md
```

### Source Code (repository root)

No engineering source changes. The delivering change is on research/paper:
`docs/lab/paper/tools/integrate.py` (7593af560) and the regenerated `docs/lab/paper/redteam-register.md` and `.json`.

**Structure Decision**: spec folder only on the engineering branch.

## Complexity Tracking

None.
