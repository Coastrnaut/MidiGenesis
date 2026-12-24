# Implementation Plan: Resume a killed run-all --rerun-all without losing finished entries

**Branch**: `feat/group-8-evidence-tools` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4536-mg-4536-runall-resume-rerun-all/spec.md`

## Summary

`mg_evidence run-all --resume` plans with `rerun_all` false because `--resume` refuses `--rerun-all`
(tools/evidence/runall.cpp:721-722). For a run started with `--rerun-all` this changes plan.json, so the plan stage's
output check fails, the plan hash in every entry's inputs changes, and finished E-NN folders are removed and run again
(runall.cpp:505-517). The repair reads `rerun_all` from the run folder's plan.json before planning (refusing an
unreadable value with exit 7 before anything is touched) and plans with it. One new test program stops a
`--rerun-all` run after its first entry's `done` record, resumes it and checks reuse, hashes and the summary; it also
checks the refusal and MG-971's registry-change behaviour.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_evidence_lib (tools/evidence), test support hb_test_support (tests/r6/hb), mg_test_harness
**Storage**: run folder files (plan.json, journal.jsonl, resume.json, E-NN folders)
**Testing**: one `mg_core_tests` program `run_all_resume`, ctest `evidence.run_all_resume_rerun_all` (LABELS evidence,
TIMEOUT 900, PASS_REGULAR_EXPRESSION `run_all_resume_rerun_all: OK`)
**Target Platform**: Windows x64 (record platform); Linux/macOS build the same code
**Project Type**: CLI tool (mg_evidence)
**Performance Goals**: none beyond today's run-all; the test plants two entries and finishes in well under 900 s
**Constraints**: offline, planted pipeline root only, no provider, no registered entry run; Qt-free (tools/evidence)
**Scale/Scope**: one function change in runall.cpp, one test program, three registration rows

## Constitution Check

- I Native toolchains: C++/CMake only; no new language or dependency. PASS
- II Offline, deterministic core: no network; mg_core untouched. PASS
- V Proportionate, honest verification: one test with a planted fault (spec-handover patch); boxes ticked only from logs. PASS
- VI No unsupported claims: the registry-change behaviour is kept, not redefined. PASS
- VII Provenance: run-folder records are read, never rewritten on refusal. PASS
- Evidence rules (CLAUDE.md): no recorded run, frozen file or sealed entry is touched; planted entries E81/E82 only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4536-mg-4536-runall-resume-rerun-all/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/run-all-resume.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
tools/evidence/runall.cpp                      # runAll: read plan.json's rerun_all on resume (FR-001..005)
tests/evidence/run_all_resume/run_all_resume.cpp  # new test program (modes: rerun_all)
tests/r6/experiments.cmake                     # registration beside evidence.run_all_* (MG-3811 block)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one row
```

The program runs under `mg_core_tests` (honesty entry `test-runners` already covers `mg_core_tests.exe`).

**Structure Decision**: a new program rather than a mode of run_all_skips, because that file belongs to MG-3811 and
its harness argument check is specific to it; the new program reuses `tests/r6/pipeline/resume/journal_common.h`
(reference, killed, resume, resumeDoc).

## Complexity Tracking

None.

## Results

2026-12-24, slot-5 at 9532f1d356 (feat/group-8-evidence-tools after merging main fc642405e1), Ninja Release:
- Build of mg_evidence, mg_core_tests, midigenesis, midigenesis_studio_core (and mg_evidence_poll, which the run-all
  selfcheck needs): rc 0, no warnings.
- `evidence.run_all_resume_rerun_all` Passed (22 checks); `evidence.run_all_*` 7/7 and `governance.r6_pipeline_*`
  (plan, order, not_run, reuse) 4/4 Passed in the final run on the reverted build (23/23).
- Planted fault planted-MG-4536-resume-plans-rerun-false.patch: the test failed exactly RRA-002, RRA-003 and RRA-005
  (SC-003); reverted, slot clean, rebuilt.
- JRS-013 (MG-971) is covered here by RRA-010; the MG-971 journal tests of tests/r6/pipeline/resume are not registered
  on this branch (named gap).
