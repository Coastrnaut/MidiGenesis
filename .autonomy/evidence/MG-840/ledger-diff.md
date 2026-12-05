# MG-840 (R6-264) differential and test evidence

Revision: f5425e14d9429009cd22dce95c8f840c6a985e4d (branch feat/mg-840-ledger-cpp-part4, main merged at afb656620). mg_ledger built windows-msvc Release.

| Command | Exit | Log | sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -N -R "<7 named tests>"` | 0, Total Tests: 7 | count-check.txt | fe8ad92ec3f54041d15e8e5cf9d9753d07a79c201ea3167c8aaa4290ef7681a3 |
| `ctest --preset windows-msvc-release -R "<7 named tests>" -j 8` (below normal) | 0, 7/7 passed | named-tests.log | e41519ed6bf811fa09161e0d32e54ce2ab0cbbf27fc477f964756dd2d59028cf |
| `ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8` | 0, 191/191 passed | governance-docs.log | 7da344fedb2b40ccbb4b6d16c522e3889c2a7c2701a072e0e6f6976d65dcc77d |
| `ctest --preset windows-msvc-release -j 8` (full Release, after the final merge of main) | 0, 1329/1329 passed | full-release.log | 9f3625bc708c3d7429e110411665205cec7aa039c34b89d9576a40304fb47fd4 |
| core-release build and tests | skipped (B6, the gate covers them) | - | - |

## Differential cases (mg_ledger vs the Python tool on separate copies)

| Command family | Driver (CTest) | Cases | Result |
|---|---|---|---|
| bind | tests/ledger_cpp/bind_diff.cmake (governance.r6_ledger_cpp_bind_diff) | 12 + cutover_docs | 12/12 SAME, cutover_docs ok |
| premerge check/order/frozen | tests/r6/process/{premerge_freshness,merge_order,spec_frozen}.cmake | 44 | all SAME (seconds masked), hook cases ok |
| generated-files | tests/r6/process/generated_files.cmake | 18 before deletion (all SAME); now mg_ledger-only plus 2 golden renders | pass |
| lint (R6-250 harness) | tests/r6/process/ledger_lint.cmake | 12 | 12/12 SAME |
| round bootstrap/amend, amend-round6 | tests/ledger_cpp/round_diff.cmake (governance.round6_bootstrap) | 35 | 35/35 SAME |

Per-case tables, kept files, intended differences and the portability scan: parity.md. Lead switch steps: switch.md.

Timing: `mg_ledger premerge check --branch HEAD --base main` on the slot: exit 0, "40 features in scope, 2.0 s"
(Python: 1.1 s); limit 10 s.
