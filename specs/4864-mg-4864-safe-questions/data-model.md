# Data model

No stored data changes. The test holds two tables.

## Question (row of the test's list)

| Field | Meaning |
|---|---|
| file | source file that builds the box, relative to `src/` |
| title | the box's title as written in the source |
| preset | the answer that Enter gives, as written in the source |
| kind | `risky` (preset is harmless), `keeps work` (Enter saves or restores), `message` (one button) |
| opened | the test function that answers the real box, here or as `file::function` in another test; for a `risky` box that no test opens, `source only:` and the reason |
| escape | the answer for Escape as written in the source; `auto` when the source names none and Qt takes No or Cancel |

Rules: one row per box in the source and one box per row; a `risky` row's preset and Escape answer are the refusing answer, and its
`opened` field is never empty.

## Dialog (row of the second list)

| Field | Meaning |
|---|---|
| name | the class of the window, or the source file that builds a plain one |
| proof | the test that presses Enter in it, as in `opened` above, or `source only:` and the reason why Enter is harmless |

Rules: one row per dialog class (and per file with plain ones) in the source, and no row without one.
