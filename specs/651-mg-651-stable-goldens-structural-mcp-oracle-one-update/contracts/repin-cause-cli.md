# Contract: scripts/repin_cause_check.py

```
python -I scripts/repin_cause_check.py --range A..B [--repo DIR] [--json]
```
Exit 0: every re-pin event has a cause; 1: violations, one line each `repin: <sha12> <path>: no cause`; 2: usage error
(bad range, not a git repo). `--json` prints `{events:[{commit,path,cause}], violations:n}`.
Allowed causes: product change (src/**, include/**, CMake file outside tests/), message line
`Re-pin-cause: <MG-n|RP-n|sha>`, or an added reason entry in the modified fixture (a `"reason":` key, or a line
starting with `reason:` or `reason=`, optionally after `#` or `//`).
