# Contract: a reply that could not be stored

| Case | Cell | Run |
|---|---|---|
| a file of a replied or held cell could not be stored | held, `factory.reply_unsaved` | stops, `factory.reply_unsaved`, exit code 5 |
| the same for a failed, refused or uncertain cell | its own state and code | stops, `factory.reply_unsaved`, exit code 5; a usage limit keeps its own stop code |
| `record.json` could not be stored either | uncertain | stops, `factory.io`, exit code 5 |

Next action of the held cell: make room on the disk; the text is in the attempt's `record.json` (`unsaved`); `factory rerun --cell N` sends
the song again and is paid again.

A later `factory run` sends only songs that were never sent.
