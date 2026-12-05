# Contract: claims-docs checks (MG-650)

Command: `python -I tests/r6/claims_docs/check_claims_docs.py <sub> [--root DIR] [overrides]`

| Sub | CTest | Overrides | OK line (PASS_REGULAR_EXPRESSION) |
|---|---|---|---|
| `readme-status` | `governance.r6_readme_status` | `--readme`, `--ledger` | `r6_readme_status: OK round [0-9]+ records [0-9]+; self-test [0-9]+/[0-9]+ planted rejected` |
| `loopback` | `docs.r6_readme_loopback_wording` | `--readme`, `--policy` | `r6_readme_loopback_wording: OK [0-9]+ triggers; self-test [0-9]+/[0-9]+ planted rejected` |
| `engines` | `docs.r6_engines_determinism_scope` | `--guide`, `--generators` | `r6_engines_determinism_scope: OK [0-9]+ libm files; self-test [0-9]+/[0-9]+ planted rejected` |
| `spec215` | `docs.r6_spec215_soft_tempo` | `--spec`, `--amendment`, `--constants` | `r6_spec215_soft_tempo: OK commit a7b6f391 full [0-9.]+ warn [0-9.]+; self-test [0-9]+/[0-9]+ planted rejected` |
| `evidence` | (not a test) | `--out P` | writes the evidence JSON; exit 0 only when all four pass |

Before its OK line, `loopback` prints one line per trigger: `trigger <Name> <never|always|after_acceptance> "<README phrase>"`;
`readme-status` prints `round expected <n> found <n>` and `records expected <n> found <n>`.

Self-test lines report `N/N` only when every planted case is rejected; otherwise the script prints
`ERROR SELFTEST: planted case <id> accepted` and exits 1 (a self-test that accepts a planted case never passes).
With overrides, only the check runs and the line ends after the counts (no self-test part); used by the self-test.

Exit codes: 0 pass; 1 check failure (lines `ERROR <code>: <message>`; codes RS1-RS6, LW1-LW5, ED1-ED3, SA1-SA6,
SELFTEST); 2 usage error or unreadable input.

Error codes: RS1 round mismatch, RS2 records mismatch, RS3 marker missing (a ledger-side drift, planted case RS4,
reports RS1/RS2), RS5 breakdown mismatch, RS6 stale "still being implemented" Round 4 row; LW1 stale phrase, LW2 no-outbound statement
missing, LW3 class mismatch, LW4 unstated or unclassifiable trigger, LW5 phrase missing; ED1 unscoped
platform-independent, ED2 byte-identical not scoped to the same build, ED3 E01 or mismatch item 16 pointer missing;
SA1 amendment missing, SA2 commit missing, SA3 full-penalty threshold differs, SA4 warning threshold differs,
SA5 original spec text missing, SA6 "soft" missing.
