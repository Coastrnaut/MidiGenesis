# Research: MG-963

## R1 What stays in run_experiment.py
- Decision: argument parsing for every form, mg_evidence location and start, the `analysis-step` loader and the thin
  `Context` (methods build an argv for `mg_evidence run step` and return the parsed answer); the MG-909 stats helpers
  `S`, `paired_test`, `one_sample_test`, `proportion_test` and the row readers stay because every eNN/analysis.py calls
  them in process.
- Rationale: analysis.py files are research-readable steps and keep calling `ctx.<method>`; moving the loader would
  force a Python-in-C++ host.
- Alternatives: delete run_experiment.py and start analysis.py from mg_evidence directly (rejected: breaks every
  runbook command line and the O9 contract).

## R2 How studio.py forwards
- Decision: `op <verb> ...` execs `mg_evidence op <verb> ...` with the same argv, `MG_OP_PYTHON=sys.executable`, stdout,
  stderr and exit passed through unparsed.
- Rationale: no key is read, so condition 10 has nothing to class on this side; one place owns each verdict.
- Alternatives: parse and re-emit the JSON (rejected: two places format the envelope).

## R3 mg_evidence location
- Decision: `--evidence-bin`, `MG_EVIDENCE`, the binary folder given to the form, then the build trees; exit 3 when
  absent.
- Rationale: tests set `MG_EVIDENCE` explicitly; operators keep their existing `--dev-bin` habit.

## R4 deviations subcommands
- Decision: forward only if mg_evidence has the verbs at implement; else keep as named exemptions.
- Rationale: MG-952 renders the generated section inside the finish but defines no standalone verb; removing the
  subcommands would break tests/r6/runner/test_deviation.py's forms.

## R5 Checks
- Decision: `governance.r7_no_duplicate_checks` is a cmake -P script reading moved.txt and scanning `def <name>` /
  `class <name>` at line start in the two files; `research.r7_runner_slim` is a cmake -P driver.
- Rationale: matches the r7 governance pattern (PASS `r7_X: OK`, FAIL `(^|\n)FAIL `); no Python needed to check
  Python.
- Alternatives: an mg_repo_check subcommand (rejected for now: needs a build; reversible).

## R6 Timing bound
- Decision: SC-006 compares process-start-to-exit of the M1 dry runs old vs new, logged, failing only above 2x when the
  old run took at least 60 s.
- Rationale: short runs are dominated by process start noise.

## R7 Inputs
- Decision: dev dry and mock runs, dev transcripts made by the test itself, planted copies; never `--bin-root`,
  registered inputs or out/; committed fixtures never name the holdout path (MG-966 check).

## R-2026-12-08a. Deviations subcommands
- Decision: forward to `mg_evidence deviations` and `mg_evidence deviation-summary` (present on 23a10f5ba).
- Rationale: same arguments; tests/evidence/runner/runner.cmake already compares the two old and new.

## R-2026-12-08b. Step order inside part 1
- Decision: 1a forwarding of the command forms first, 1b name removal with importer dispositions.
- Rationale: 1a changes no imported name, so it can merge alone; 1b touches about 45 test files and needs the oracle
  runner export fixture.
- Alternatives: one commit for everything (a half-converted importer would break the batch gate).
