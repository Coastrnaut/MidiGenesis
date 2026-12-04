# Contract: mg_ledger command line (MG-837 scope)

```
mg_ledger [--root DIR] validate
mg_ledger [--root DIR] roundtrip IN OUT
```

| Item | Rule |
|---|---|
| `--root DIR` | repository root; default: walk up from the working directory to the first folder holding `.git` |
| environment | `MG_LEDGER_PATH`, `MG_PLAN_PATH`, `MG_ID_MAP_PATH` as in ledger.py (relative paths against the working directory) |
| `validate` stdout | `ERROR <message>` per violation in ledger.py order, then `ledger valid` or `<n> violation(s)` |
| `validate` exit | 0 valid, 1 violations or internal error (internal error: empty stdout, reason on stderr) |
| `validate` writes | nothing |
| `roundtrip` | loads IN, writes OUT in ledger.py's writer form with IN's line ending; exit 0, 1 when IN cannot be read or parsed |
| usage errors | unknown or missing command, wrong argument count: exit 2, usage on stderr |

## Harness contract (`cmake -P tests/ledger_cpp/ledger_diff.cmake`)

| Variable | Meaning |
|---|---|
| `MG_LEDGER` | path of the mg_ledger executable |
| `PYTHON` | Python 3 interpreter (`-I` is always added) |
| `REPO` | repository root (ledger.py's ROOT, mg_ledger's `--root`) |
| `SCRATCH` | private scratch folder (recreated) |
| `COMMAND` | the ledger command and its arguments (CMake list) |
| `CASES` | case files (empty: the real ledger only) |
| `REPORT` | optional Markdown report path |
| `PERTURB_CPP` | optional case file applied to the mg_ledger copy only (negative test) |
| `CASE_ENV` (set by a case file) | extra `NAME=value` environment entries for both tools of that case |
| `NATIVE_EOL` | ON: convert the input copy to the platform newline before both runs (write commands) |

Result: `CASE <name>: SAME` lines; on any difference `CASE <name>: DIFFERENT ...` and a fatal error (exit 1).
