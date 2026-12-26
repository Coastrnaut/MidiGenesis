# Data model

No stored data changes. The test holds one table.

## Question (row of the test's list)

| Field | Meaning |
|---|---|
| file | source file that builds the box, relative to `src/` |
| title | the box's title as written in the source |
| preset | the answer that Enter gives, as written in the source |
| kind | `risky` (preset is harmless), `keeps work` (Enter saves or restores), `message` (one button) |
| opened | the test function that opens the real box, or the reason why it is not opened here |

Rules: one row per box in the source and one box per row; a `risky` row's preset is the refusing answer.
