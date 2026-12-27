# Data model

No stored data changes. `test_safe_questions` holds one more table.

## Window (row of the list)

| Field | Meaning |
|---|---|
| name | the class of the window, or the source file that builds a plain one |
| proof | the test that presses Enter in it, here or as `file::function` in another test; or `source only:` and the reason why Enter is harmless |

Rules: one row per class (and per file with plain windows) in the source, and no row without one. A reason "no button is preset" holds only
when the file that builds the window presets none and takes every push button out of Qt's choice.
