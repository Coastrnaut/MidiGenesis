# Implementation Plan: A registered summary never holds results of a development run

**Branch**: `feat/mg-5367-bin-root-resume-dev` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

MG-5366 reads the marks of a run folder and refuses at the first registered one. That reading becomes a function of its
own, which collects the first mark of each kind; a second step decides for `--dev-bin` and for `--bin-root`.

## Technical Context

**Language/Version**: C++20, `mg_evidence` (tools/evidence), Qt-free
**Primary Dependencies**: none new
**Storage**: the run folder's own files, read only; no new field
**Testing**: `mg_core_tests run_all_resume`, CTest `evidence.run_all_resume_kind` (MG-5366) and `evidence.run_all_resume_registered`
**Target Platform**: Windows, Linux, macOS
**Performance Goals**: at most three small JSON files per entry folder are read, once, at the start of a resume
**Constraints**: no option overrides it; a refusal writes nothing; older journals stay readable
**Scale/Scope**: about 30 lines in one source file, one test mode

## Constitution Check

| Rule | Holds |
|---|---|
| Qt-free core | yes, mg_core isn't touched |
| Offline default | yes, nothing is sent |
| Evidence kept, records of finished features not reopened | yes: a refusal is added; MG-950, MG-971 and MG-4536 keep their contracts. MG-5366 isn't recorded yet; only its message for a mixed folder changes |
| Frozen experiment files | not touched |
| No new Python | yes |

## Project Structure

```text
tools/evidence/runall.cpp                          folderKind(): the marks; refuseOtherKind(): the decision for both resumes
tests/evidence/run_all_resume/run_all_resume.cpp   mode "registered"
tests/r6/experiments.cmake                         the CTest entry
```

## Order of the steps in a registered resume

1. arguments, sealed and paid guard, registry check, stream lock, shared preflight (as today; none writes in the run folder)
2. **new**: the marks of the folder; refuse here
3. plan.json's choice, plan, journal, leftovers, stages (as today)

## Complexity Tracking

None.
