# Implementation Plan: A development resume never changes a registered run's folder

**Branch**: `feat/mg-5366-resume-keeps-run-folders` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

`run-all --resume` with `--dev-bin` first reads which kind of run made the folder. A registered one, and one of unknown
kind that holds entries, is refused (exit 7) before the journal is opened. A new run writes its kind into the journal's
first record, so that the check doesn't depend on how far the run came.

## Technical Context

**Language/Version**: C++20, `mg_evidence` (tools/evidence), Qt-free
**Primary Dependencies**: none new
**Storage**: the run folder's own files; one new field in one journal record
**Testing**: `mg_core_tests run_all_resume`, CTest `evidence.run_all_resume_kind`
**Target Platform**: Windows, Linux, macOS
**Performance Goals**: at most three small JSON files per entry folder are read, once, at the start of a resume
**Constraints**: no option overrides it; a refusal writes nothing; old journals stay readable
**Scale/Scope**: about 90 lines in two source files, one test mode

## Constitution Check

| Rule | Holds |
|---|---|
| Qt-free core | yes, mg_core isn't touched |
| Offline default | yes, nothing is sent |
| Evidence kept, records of finished features not reopened | yes: MG-950, MG-971 and MG-4536 keep their contracts; this feature adds a refusal before them |
| Frozen experiment files | not touched. The tool's behaviour in a registered start or resume stays, except for the new journal field |
| No new Python | yes |

## Project Structure

```text
tools/evidence/journal.h, journal.cpp   Journal::mode; append() adds it to the record "start plan"
tools/evidence/runall.cpp               refuseOtherKind(): the check; called first on a --dev-bin resume
tests/evidence/run_all_resume/run_all_resume.cpp   mode "kind"
tests/r6/experiments.cmake              the CTest entry
```

## Order of the steps in a development resume

1. arguments, sealed and paid guard, registry check, the stream lock of a profile (as today; none writes in the run folder)
2. **new**: the kind of the folder; refuse here
3. plan.json's choice (MG-4536), plan, journal, leftovers, stages (as today)

A folder without a journal passes step 2, so today's exit codes for it stay.

## Complexity Tracking

None.
