# Data model: MG-1036

## Map file `cmake/test_selection_map.tsv`
UTF-8, tab separated, header `pattern	selector	note`; `#` lines and blank lines ignored.
- pattern: repository-relative glob (R4). Required.
- selector: `test:<regex>` | `label:<regex>` | `full`. Required; anything else is a load error with the line number.
- note: free text, required (why the row is safe).

## Changed path (input `--changes FILE`)
One line per path: `<kind>\t<path>`; kind in `A M D R-old R-new U` (U untracked). Paths `/`-normalised.

## Selection record `<OUT>/selection.txt` (rewritten every run)
```
test-select v1
verdict <selected|full-gate|no-changes>
change <kind> <path> rows=<n> inputs=<n>
reason <text>                 # one per full-gate reason
select <test name> <reason>   # map:<line> or input:<declared value>; repeated per reason
```
Plus `<OUT>/selected.txt` (selected test names, sorted, unique; empty on full-gate) and `<OUT>/run.txt` (every
name the run must report: selected + smoke, or the gate set). The record also has `run <names|gate-label|all> smoke=<on|off>`.

## Verify result (stdout)
`case <name> <pass|fail|not-run>` per selected case, `extra <name> <status>`, last line
`test-select verify: <pass|fail|incomplete> selected=N passed=N failed=N not_run=N`.

## State
verdict: no-changes -> smoke only (or refusal with SMOKE=OFF); selected -> selected + smoke; full-gate -> tier_gate.
