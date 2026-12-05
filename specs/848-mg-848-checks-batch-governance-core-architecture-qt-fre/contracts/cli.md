# CLI contract: mg_repo_check subcommands of batch R6-272

Common: `mg_repo_check <subcommand> [--root DIR] [--files LIST] [--self-test] [--plant DIR]`. Exit 0 pass, 1 defects
(or a failed self-test case), 2 unreadable input, layout error or usage error.

| Subcommand | Extra options | Pass line (stdout) | Defect lines |
|---|---|---|---|
| `architecture` | - | `architecture clean (N source files, R rules, A ADRs, T linked targets)` | `ARCH <rule> <loc> <dep>`, `ADR <stem> <problem>`, then `N architecture problem(s)` |
| `qt-free-core` | - | `qt_free_core_check: covered ...` and `qt_free_core_check: OK (N files, no Qt or network includes)` | `REFUSED <file>:<line>: includes <name> (<kind>); ...`; `qt_free_core_check: layout error: ...` (exit 2) |
| `qt-forward-decl` | - | `qt_forward_decl_check: OK` | `ERROR <file>:<line>: elaborated 'class Q...*' inside a namespace ...` |
| `workspace-access` | - | `workspace_access_check: OK (N files scanned, 10 commands)` | `ERROR direct database access ...`, `ERROR SQL text built from values in <file>:<line> ...`, `ERROR command ...` |
| `accessibility-claims` | - | `accessibility claims: OK (N files scanned, 0 unsupported claims)` | `ERROR <file>: unsupported accessibility claim: <excerpt>` |
| `provider-privacy` | - | `provider privacy: OK (P provider sections, S sources, 0 blanket claims)` | `ERROR <file>: ...`, then `FAIL: N defect(s)` |
| `threat-model` | `--write` | `threat model clean (N threats, F scanned files, A allowlist entries)` | `THREAT ...`, `REGISTER ...`, `STALE ...`, `SURFACE ...`, `ALLOWLIST ...`, then `N threat-model problem(s)` |

Self-test pass lines: `qt-free-core`/`qt-forward-decl`: `<name> self-test: OK (N cases)` (contains `self-test: OK`);
`accessibility-claims`: `accessibility claims selftest: all N claims detected, M allowed texts accepted`;
`provider-privacy`: `provider privacy selftest: all N defects detected`.
