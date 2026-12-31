# Data model: MG-5040

No stored data changes.

`RecordsOutside`, made each time the window reads its state:

| Field | Meaning |
|---|---|
| `apiFolder` | Full path of the song's Claude API folder, empty when it holds no record |
| `cliFolder` | Full path of the song's Claude Code folder, empty when it holds no record |
| `cliAnswers` | The Claude Code folder holds kept answers, or can't be looked at |
