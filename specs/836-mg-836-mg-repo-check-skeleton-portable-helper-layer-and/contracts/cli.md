# Contract: mg_repo_check command line (MG-836)

```
mg_repo_check list
mg_repo_check self-test [--root DIR]
mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test] [subcommand arguments]
```

| Exit | Meaning |
|---|---|
| 0 | passed |
| 1 | defects (one line each) or a failed self-test case (`FAIL <case>: <reason>`) |
| 2 | usage error, unknown subcommand, unreadable file, malformed JSON |

| Subcommand | CTest names | Success line | Defect line |
|---|---|---|---|
| `active-scope` | governance.active_scope, governance.active_scope_negative (`--self-test`) | `active scope clean (<n> files scanned; 3 allowlisted with justification)` | `SCOPE <path>:<line> <term>` |
| `edit-paths` | governance.edit_paths (pass rx `edit_paths_check: OK`), governance.edit_paths_negative (`--self-test`) | `edit_paths_check: OK (<rows> paths, <kinds> change kinds)` | `ERROR ...` |
| `artwork` | docs.artwork (pass rx `artwork check: [0-9]+ source files scanned, 16 original icons, 0 defects`) | `artwork check: <n> source files scanned, <m> original icons, 0 defects` | `ERROR <rule>: ...` |
| `batch-parity` | governance.r6_repo_check_batch_parity (pass rx `batch parity: OK`) | `batch parity: OK (<tests> tests, <records> records)` | `DEFECT <file>:<line> <text>` |
| `self-test` (built in) | governance.r6_repo_check_helpers (pass rx `repo_check self-test: OK`) | `repo_check self-test: OK (<n> cases)` | `FAIL <case>: <reason>` |

`<subcommand> --self-test` prints `<subcommand> self-test: OK (<n> cases)`.

CMake: `mg_add_repo_check(NAME <ctest name> CHECK <subcommand> [ARGS ...] [WILL_FAIL] [FIXTURE <dir>] [PASS_REGULAR_EXPRESSION <rx>])`.
