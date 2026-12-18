# Research: MG-3534 dispositions

Checked on feat/mg-3532-3535 (2026-12-18) against the Release tree `ctest -N` (2672 tests) and `git grep`.

| # | Item (source row) | State | Evidence | Home or reason; look again |
|---|-------------------|-------|----------|----------------------------|
| 1 | P3 checker self-tests only when checker files change (P-E-0187) | not adopted | no `checker-selftest` label in cmake/gate.cmake, tests/ or .github/; the gate's test-product step runs only the product guards (tests/gate_scope.cmake); windows-ci, linux-ci and macos-ci run `ctest -LE "^registered_run$"`, every self-test included, on every push | P3's acceptance 2 and 3 (CI runs the self-tests on every main push; a broken checker is caught by CI) already hold, and the fast gate (decision 96) took the time P3 aimed at. Look again when phase 2 stops CI running the self-tests, or the test-product step exceeds 30 min on three gates in a row |
| 2 | P7 CI-parity smoke in the lead gate (P-E-0188) | not adopted | all 516 `test_*` Qt tests are registered with `QT_QPA_PLATFORM=offscreen` (json-v1 of `ctest --show-only`), so the gate already runs them headless; governance.owner_scripts is C++ (mg_repo_check owner-scripts) and in the gate list; the other CI-only causes (runner disk and PDB limits, the Qt install action) exist only on the hosted runner | Look again when a failure passes the lead gate and fails CI on the same revision twice within 7 days, or CI on main stays red over 6 h |
| 3 | Anchor fix: dispositions cite a quoted anchor, not a CLAUDE.md line number (RR18-0025) | done | `git grep -E "CLAUDE\.md(:| line )[0-9]"` over tests, tools, cmake, docs/lab/engineering and the ledger finds only a planted case in tools/repo_check/checks/no_python_tooling.cpp; tests/governance/repo_structure/python_exceptions.tsv cites quoted anchors ("CLAUDE.md: citations.py") | home: python_exceptions.tsv, read by mg_repo_check python-policy (governance.r8_no_python_selftest) |
| 4 | Coverage-index row-count check (RR18-0027) | record only | delivered as governance.coverage_index_counts (46d8debe9, CR-19), retired by phase 2 D3 (cf1b87619); not in `ctest -N` | home: docs/lab/engineering/backlog/coverage-index.tsv (data kept); no check now |
| 5 | python-check-profile revalidation (CX015-0030) | record only | the profile measured the Python checkers, all ported to mg_repo_check; `git grep` finds no PowerShell module lookup (Import-Module, Get-Module) or indexed-blob cache in tools/, tests/governance or cmake/ | reason: the measured tooling no longer exists, so there is nothing to revalidate |
| 6 | MG-1185 no-growth ratchet data (63 area rows) | record only | docs/lab/history-words/engineering-ratchet.tsv; its check governance.no_round_wording was retired by phase 2 D3 (not in `ctest -N`) | home: that file; history checks are removed under owner decision 97 |
| 7 | ebr-007 owner waiver | record only | docs/lab/engineering/gates/ebr-007-waiver.json | home: that file; the waiver mechanism is held by governance.gate_waiver |
| 8 | Engineering allow-list | record only | docs/lab/history-words/engineering-allow-list.tsv, read by tools/repo_check/checks/round_wording.cpp, whose tests were retired by phase 2 D3 | home: that file |
| 9 | Core-step dropped tests (484) | record only | tests/governance/gate_core_step/core-step-dropped-tests.tsv | home: that file, held by governance.gate_core_step_dropped_list and its selftest |
| 10 | PAUSE marker in every driver (codex-wave-018:26) | not carried | the paid lanes ended on 2026-12-12 and no driver runs; tools/evidence/journal.h keeps the pause hook (`--test-pause-file`) | reason: no lane to carry it; look again before the next paid or quiet-window lane starts |
| 11 | Anchor wording (codex-wave-018:26) | done | same as row 3 | home: row 3 |
| 12 | Fuzz recheck (codex-wave-018:26) | open | the source names it only; no fuller text on main or steer/codex | home: a row in "Unallocated and held items" asking the owning reader what is to be rechecked |
| 13 | Inventory evidence (codex-wave-018:26) | done | cmake/gate.cmake writes `<step>-inventory.txt` and checks the waived name is listed once and executed = inventory - 1 (CR-01) | home: governance.gate_waiver |

## Decisions

- **Decision**: P3 and P7 not adopted, gate unchanged. **Rationale**: their aims are met by the fast gate, CI and
  headless registration; the conservative option changes nothing. **Alternatives**: adopt P3 (adds a label and a
  manifest field for little time saved now); adopt P7 (a gate step that would reproduce no remaining CI-only cause).
  Recorded as a reversible lead decision (2026-12-18, MG-3534).
- **Decision**: rows naming retired checks say "retired by phase 2 D3" and point to the data file.
