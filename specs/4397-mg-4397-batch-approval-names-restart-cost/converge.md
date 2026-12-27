# Outside converge: MG-4397 (the approval of a batch names what a restart costs)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged
- Gaps: 0

Text: `fac::kRestartCostText`, include/midigenesis/ai/factory.h:108-114. CLI = src/cli/factory_batch_cli.cpp (entry `midigenesis factory ...`).
Every test below is `tier_gate` and Passed in gate 2 (C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv).

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001, SC-001 | one constant, used at CLI:154 (ask worst case), :256 (interleave --dry-run), :278 (help), :351 (consent recorded), :597 (plan / run --dry-run); window src/gui/factory_ask_view.cpp:165; tab src/gui/factory_run_page.cpp:345 | cli.factory_ask (tests/cli/factory_ask.cmake:81 holds its own copy of the words); test_factory_ask (:190); test_factory_panel (:517) | the full text, compared word for word by all three tests | none |
| FR-002 | window "Make a batch of songs" plan text factory_ask_view.cpp:165 above Approve; Run page with the fingerprint factory_run_page.cpp:345 | test_factory_ask; test_factory_panel | checked | none |
| FR-003 | `factory ask` CLI:154, `factory plan` / `run --dry-run` :597, `interleave --dry-run` :256, `factory consent` :351 | cli.factory_ask | checked once per output | none |
| FR-004 | "nothing is resent" removed from the two worst-case texts (CLI:154, factory_ask_view.cpp); other uses in src/ are about single sends, not the batch worst case | cli.factory_ask; test_factory_ask | absence checked | none |
| FR-005, SC-002 | restart/rerun/new-plan behaviour in src/ai/factory/factory_run.cpp (unchanged) | cli.factory_ask (six songs: second start sends 1, rerun 1, new plan 6); test_factory_panel (rerun under the same approval, new plan refused with consent.required) | n/a | none |
| FR-006, SC-003 | the text enters no plan, request or approval file; consentStale unchanged | cli.factory_ask (fingerprint equal to a program from before; text in no run-folder file) | n/a | none |
| FR-007 | no send-path change | cli.factory_ask; core.factory_ask | n/a | none |
| FR-008 | lines `plan sha256 ...`, consent command, "nothing was sent" kept (CLI:255-257) | cli.factory_ask | checked | none |
| FR-009 | docs/cli/README.md:765, docs/guides/ai-composer.md:1779, docs/guides/privacy-security.md:321 | read (guides are paraphrases, which FR-009 allows) | by reading | none |
| FR-010 | tests use `--fake-claude` / test route | all of the above | n/a | none |

tasks.md boxes T002-T016 are open although the code and tests exist (this reader ticks nothing). The planted-fault tasks T013-T015 have
no red log named in tasks.md. No Convergence phase appended.
