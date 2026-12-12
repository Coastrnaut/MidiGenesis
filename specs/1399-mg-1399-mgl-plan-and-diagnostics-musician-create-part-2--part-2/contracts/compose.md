# Contract: `midigenesis_ws compose DIR --brief` (MG-1399)

`--brief TEXT` is the text itself; a value that ends in `.json` is a file with an `mg.composer.brief/1` record.

| Given | Title |
|---|---|
| `--title T` | T |
| brief `... titled "T" ...`, `title: T` | T |
| other brief | its first words, first letter in upper case; when longer than 60 bytes cut at a word, then ` (xxxxxx)` |
| `--preset` or other options, no brief | `<preset name> song` |
| no options | the reference study's title |

`--preset`, `--tempo`, `--key` and `--form` win over the brief. Errors: the known `composer.brief.*` codes, exit 2.
