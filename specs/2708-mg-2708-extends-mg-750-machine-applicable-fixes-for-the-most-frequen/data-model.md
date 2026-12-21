# Data model: MG-2708

## Fix preview (`mg.mgl.fix_preview/1`)

| Field | Meaning |
|---|---|
| problem | number, code, message, line, column |
| rationale | the reason of the fix |
| changes | list of {line, before[], after[]}; for a JSON plan {pointer, before, after} |
| problems_left | the errors and warnings of the corrected plan |
| metre | before, after (list of "bar: n/d"), state equal, changed or not_known |
| locks | state none, kept, changed or not_known (the corrected plan cannot be played yet); the reason when changed |
| passage | first and last bar; whole song or not |
| notes_before, notes_after | state listed or not_available with the reason; total; at most 200 of {track, bar, beat, pitch, length in quarter notes, velocity} |
| difference | added and removed notes inside the passage, added and removed outside |
| safe | true only without a reason |
| reasons | list of {code, text}; codes `mgl.fix.problem_remains`, `mgl.fix.new_error`, `mgl.fix.metre_changed`, `mgl.fix.locked_changed` |

Notes are equal when track name, start, length, pitch and velocity are equal.

## Counterexamples (`mg.mgl.counterexamples/1`)

| Field | Meaning |
|---|---|
| counterexamples | list of {type, constraint (hard or soft), code, line, column, statement, found, required}; hard first, plan order |
| left_out | {hard, soft}: how many were not listed (at most 20 of each are) |
| keep | list of statement names, for example `SECTION A`, `TRACK BASS`, `TEMPO` |
| keep_checked | false when the plan does not load |

`required` is the hint, else the reason of the offered fix, else "a plan that passes this check".

A plan in JSON form has no statements by words: `statement` is then the pointer and the keep list is empty.
