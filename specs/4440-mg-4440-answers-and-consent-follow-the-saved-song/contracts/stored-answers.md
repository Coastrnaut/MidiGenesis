# Contract: Stored answers of this song

## Reader

`storedAnswers(folder)` gives rows (data-model.md) and problems. It opens files for reading only.

| Case | Result |
|---|---|
| folder missing or empty | no rows, no problem |
| a line of `calls.jsonl` that isn't a record | problem "line N of calls.jsonl can't be read"; the rest is read |
| a record of another schema | the same, with "of another version" |
| a `reply_path` that leads out of the folder | treated as a missing file; never opened |
| file without a record, record without a file | a row with what is known |
| a record without a path (written before the paths were), its number in one line only, and `call-N.txt` is there | that file is its answer |
| a successful record without a path and without such a file | a row, "the file is missing" |
| a failed record without any file (a call that brought nothing) | no row |

## Window

Object names: button `aiVerbStoredAnswers`, window `storedAnswersWindow`, list `storedAnswersList`, text `storedAnswersText`, buttons `storedAnswersFolder` and `storedAnswersClose`, lines `storedAnswersNote`, `storedAnswersNone` (only with no row) and `storedAnswersProblems` (only with problems).

| Case | Text |
|---|---|
| title | "Stored answers of <song>" |
| a row | "<date time>, <action>, <model>" and, when it applies, " (mock, not a real model)", ", raw output", ", not used: <code>" or ", the file is missing" |
| no row | "No answer of Claude Code is stored for this song." |
| always below | "Answers of the Claude API aren't stored here. They are only in the window where they came, until you save them as a file." |
| problems | "Not everything could be read: <problem>; <problem>." |
| the folder doesn't exist | the button for the folder is off |

## New-song window

After a save, when the window stays open: "What you ask from now on belongs to the next new song. Answers that came before are listed with the saved song." It follows the sentence about where the song is stored.
