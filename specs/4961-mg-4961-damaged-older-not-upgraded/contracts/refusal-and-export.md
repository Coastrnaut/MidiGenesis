# Contract: a damaged song of an older format

| Way | Answer | Song folder |
|---|---|---|
| a writing command, also `studio` commands | exit 5, `ws.health.corrupt`; the text of spec.md, New wording | song file unchanged, no safety copy; the lock file as today |
| the tool server with write rights | the same code and text; the server ends with exit 3 as for any failed open | the same |
| `export` to `.mid`, `.mgproj`, `.json`, the version is readable | exit 0, the file is written | nothing written |
| the same, the version is damaged | exit 5 with the damage named; no file | nothing written |
| the same, the song is open elsewhere | exit 7, `ws.cli.in_use` | nothing written |
| `export` to `.mgarchive` | as a writing command | the same as there |
| `health`, `validate` | exit 5 with all findings (MG-4909) | nothing written |

A healthy song of an older format: a writing command upgrades it after one safety copy; `export` reads it without an upgrade.
