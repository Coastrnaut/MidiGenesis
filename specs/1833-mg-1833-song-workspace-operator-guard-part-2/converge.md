# Converge: MG-1833 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md.

The spec takes research's ruling through clarify: models come from attempt records; in a legacy paid-lane wire log the
requested model is in the dispatch line and the served model is the result line's `response_model`, and there is no
effort.

The provenance-check code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> tools/evidence/provenance_check.cpp `provenance-check` command.

The test is `evidence.provenance_check`, with LABELS evidence and TIMEOUT 300. It is cmake -P
tests/evidence/provenance/provenance.cmake, and it runs the real binary on synthetic fixtures. Abbreviations in the table:
- P = tools/evidence/provenance_check.cpp
- T = tests/evidence/provenance/provenance.cmake

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | P call/step comparison (argv, count, order, exit at P:130-150) | T order/extra/missing/argv/exit drifts; plants a, e red | none |
| FR-002 | P:172-198 attempt records, P:210 legacy wire log (no effort) | T model drifts and legacy case; plants b, g, h red | none |
| FR-003 | P:268-354 timeout per command line | T timeout drift; plant c red | none |
| FR-004 | P verdict `not_run` / `provenance_mismatch`, rules not checked | T no-wire-log case; plant d red | none |
| FR-005 | reads only, writes only `--out` | T byte-identical inputs | none |
| FR-006 | `badInput` typed refusals, no report | T malformed cases | none |
| SC-001..003 | as above | evidence.provenance_check Passed (prov2, testC); plants a-h red 1 of 1 each; plant f (secret printed) red | none |

End-to-end check (brief rule 3b): T runs the real binary. The command only reads and writes one report, so it starts no
program and sends nothing.

Slip fixed on this branch (9532f1d356): the test's fixture overlay used file(COPY), which skips a file whose timestamp is
equal, so every drift case passed for the wrong reason. It now uses file(COPY_FILE).

Constitution: no core change, no network, every change has a test.
