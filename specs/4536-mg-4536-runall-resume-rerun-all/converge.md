# Converge: MG-4536 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md.

The run-all code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> tools/evidence/runall.cpp command `run-all` -> `runAll` -> `resumedRerunAll`.

The test is `evidence.run_all_resume_rerun_all`, with LABELS evidence, TIMEOUT 900, and PASS_REGULAR_EXPRESSION
`run_all_resume_rerun_all: OK`. It is the program `run_all_resume` in mg_core_tests and is registered in
tests/r6/experiments.cmake. Abbreviations in the table:
- R = tools/evidence/runall.cpp
- T = tests/evidence/run_all_resume/run_all_resume.cpp

End-to-end check (brief rule 3b): T runs the real mg_evidence binary, stops a `--rerun-all` run right after `done:E81`
(kill point), and resumes it.
- Nothing is lost: E-81 files have the same sha256 (RRA-003).
- Nothing is done twice: E81 is reused, not run again (RRA-002), and only E82 runs (RRA-004).
- It makes no paid request: the stand-in only.

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | R:307 `resumedRerunAll`, R:351-353 | T RRA-000, RRA-002, RRA-004 | none |
| FR-002 | R:166 plan with the resumed value, then MG-971 reuse | T RRA-002, RRA-003 | none |
| FR-003 | R:628 `summary["rerun_all"]` | T RRA-005 | none |
| FR-004 | R:304-320 refusal `evidence.refused.plan_unreadable` (exit 7) | T RRA-008, RRA-009 | none |
| FR-005 | the plan is unchanged by a registry change; MG-971 JRS-013 decides | T RRA-010 | gap named below |
| FR-006 | R:748-749 usage error | T RRA-011 | none |
| FR-007 | R:351 keeps `a.rerunAll` when not resumed | T RRA-007; evidence.run_all_* 7/7 | none |
| SC-001 | as FR-001/002 | T RRA-002, RRA-003 | none |
| SC-002 | as FR-004 | T RRA-008, RRA-009 | none |
| SC-003 | plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4536-resume-plans-rerun-false.patch | it failed exactly RRA-002, 003 and 005 | none |
| SC-004 | unchanged tests | governance.r6_pipeline_* 4/4, evidence.run_all_* 7/7 (23/23 run) | none |

JRS-013 (MG-971: after a registry change, a resume runs every stage again):
- Cover: on this branch, JRS-013 is covered by RRA-010 in `evidence.run_all_resume_rerun_all`, for a stopped `--rerun-all`
  run.
- Gap: MG-971's own journal tests in tests/r6/pipeline/resume/journal_*.cpp (JRS-001..015) are not registered on this
  branch, so JRS-013 for an ordinary run has no registered test here.
- This gap belongs to MG-971's registration, not to MG-4536. It is named for the lead.

Constitution: core untouched, so the Qt-free rule holds. There is no network, provider or key use. Every change has a
test.
