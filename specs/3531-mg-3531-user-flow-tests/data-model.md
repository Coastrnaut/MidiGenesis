# Data model: MG-3531

## Flow row (tests/docs/user_flows/user-flows.tsv)

Tab-separated, one row per flow, lines starting with `#` are comments; a header line `id	flow	state	tests	note`.

| Field | Rule |
|---|---|
| id | `W7-NN`; the 19 audit ids exactly, each once |
| flow | plain words, not empty |
| state | `covered` or `open` |
| tests | comma-separated CTest names (registered in the configured build), or `-` |
| note | covered: what the test drives (not empty); open: the reason and the follow-up (not empty) |

A covered row names at least one test. An open row may name partial tests but must give a reason.

## Fuzz case

| Field | Rule |
|---|---|
| index | 0..511 |
| class | index % 6: 0 kind, 1 bad text, 2 locked track, 3 over limit, 4 bad plan, 5 valid control |
| input | the tool input object {kind, change, reason} built from fixed pools and the seeded generator |

Invariant after every case: the state's current sequence and content revision are unchanged; refused case: nothing
staged; accepted case: stage refused, or pending result keeps the locked track byte-identical; the pending change is
rejected afterwards.
