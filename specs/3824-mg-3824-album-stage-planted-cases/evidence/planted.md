# Planted faults

Method: the test swaps each of the 14 labels in memory in turn and requires the message `<case>: found ...` for exactly that case; it does the
same with a dropped case, a doubled case, a missing reason, a changed file, an extra file and a changed index. A run on the unchanged set passes.

One label was also swapped in a copy of the files outside the repository, without a new version of the index:

| Fault | Program | Result | Line |
|---|---|---|---|
| label of `FX-A2-F` changed from `violated` to `holds` in `cases.json` | `album_stage_cases_check` | failed | `cases.json changed without a new version` |

The sha256 value of the index refuses that copy before any label is compared. The label comparison itself is shown by the 14 swaps in memory.
