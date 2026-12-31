# Contract: what the person sees

| Case | Text |
|---|---|
| Opening or New song, a typed text gives way | "You typed a different plan text\|song brief before; it is kept in `<file>`." |
| The same, no file possible | "You typed a different plan text\|song brief before; it is kept below the text in the plan editor." |
| The same, the typed text looks like it holds an access key | "You typed a different plan text\|song brief before; it contains something that looks like an access key, so it is not in a file. It is kept below the text in the plan editor." |
| Opening, the song has no text and does not take the typed one | "Your plan text\|song brief could not be stored with the song; it is kept in `<file>`." |
| The same, no file possible | "Your plan text\|song brief could not be stored with the song, and no file could be written for it. It is only in this window." |
| Typing a plan text that the song does not take (plan state) | "Not stored with the song: `<reason>`. This text is only in this window." |
| Typing a brief that the song does not take (in the panel) | "The brief cannot be kept: `<reason>`" |
| Switch, the song did not take the text | "Your plan text\|song brief could not be stored with the song; it is kept in `<file>`." after "Active branch: ..." |
| Switch, no file possible either | "Branch not switched. Your plan text\|song brief could not be stored with the song, and no file could be written for it. Nothing was changed." |
| Closing, a text stands only in the window (message "Text not stored with the song", OK) | "Your plan text\|song brief could not be stored with the song; it is kept in `<file>`." and "The song folder is `<folder>`." |
| Closing, no file possible (question; "Go back" is preset, "Close anyway (discard)") | "Your plan text\|song brief could not be stored with the song, and no file could be written for it. If you close the studio now, it is lost." |
| After "Go back" | "Not closed: a text is only in this window." |
| A text that looks like it holds an access key, in each row without a file | in place of "could not be stored ... for it": "Your plan text\|song brief contains something that looks like an access key, so it was not stored with the song or in a file." |
| A stored brief that is unreadable and holds such a key | "The brief cannot be kept: the stored brief could not be read, and it contains something that looks like an access key, so it was not copied to a file." |
| A style or tuning that the list lacks | "`<name>` (not in this list)" |
| A stored brief is unreadable (in the panel) | "The stored brief could not be read (`<code>`); it was left unchanged." (as today) |
| The first edit after that (in the panel) | "The stored brief could not be read; it is kept in `<file>`." |
| The same, no file possible: the edit isn't stored, the unreadable brief stays stored | "The brief cannot be kept: the stored brief could not be read, and no file could be written for it." |

File names: `plan-text-` or `song-brief-`, then `typed-before-opening-`, `not-stored-` or `unreadable-`, then date and time; `.mgl` for a plan text,
`.txt` for a brief. A number is added when the name is taken.

The opening texts, and those of a switch that name a file, are shown in the status line and in a notice that stays.
