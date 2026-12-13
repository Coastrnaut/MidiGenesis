# Research: MG-3463

## D1 What belongs to the mode

- **Decision**: remove the three option lines of the head, the block from `set(py "-")` to the row table, the variable
  `_rows` and the final report.
- **Rationale**: the rows are written only into the report, and the report is written only with the mode on.
- **Alternatives**: repair the mode. Rejected: the program it calls is gone, and its result is recorded.

## D2 How failures reach the end of the script

- **Finding**: a failing case adds its name in a helper, and the case function passes the list up to the script right
  after it, in the same branch. The second hand-up, inside the mode's block, only served the mode's own failures.
- **Decision**: keep the first hand-up untouched; the second goes with the block.

## D3 Readers

- **Finding**: `git grep` for the script name finds the registration, the test audit row, the disposition row and a list
  of scripts in `tests/r6/end_user_paths/honesty-reasons.json`. All name the file or the test, none names the options.
- **Decision**: none of them changes.
