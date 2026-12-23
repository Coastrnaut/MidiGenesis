# Data model: MG-3986

## Row of the plan (`PlanSection`)

| Field | Meaning | Stored |
|---|---|---|
| `label` | the name the person sees and the generated plan has | always |
| `bars` | length | always |
| `from` | the name of the section in the AI's plan the row came from | only if it isn't empty and differs from `label` |

`from` follows the limits of `label` (one line, same length). A `from` that names no section of the AI's plan has no effect: the row is then
matched by its name.

## Matching

1. In row order, a row with `from` takes the section with that name, if it is still free.
2. In row order, each other row takes the section with its own name, if it is still free.
3. A row without a section is new: name and length only.
4. A section without a row is removed.

## Key

A tonic (`A` to `G`, with `#` or `b`) and a mode of the program's scale list. A tonic without a mode is major.

## States of an edit

used in full -> the plan is generated; not usable -> refused, nothing stored. There is no third state.
