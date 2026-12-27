# Contract: the name list

**Reader** (core, no Qt): the place of the list for a given settings file (or none), and its content or the error
`ws.name_list.unreadable`. The message names the path and one cause: not a file, larger than 256 KiB, cannot be opened, not plain UTF-8
text, not there.

`MIDIGENESIS_NAME_LIST=none`: no list. It doesn't change a list beside the window's own settings file.

**Window**: "Ask AI for a plan" with an unreadable list: status text with the message, step unchanged, no request recorded. With a list the
status text of the question ends with "N name(s) of your list are checked." The repair field: an unreadable list gives "Not saved" with the
message; a listed name gives `plan.artist_reference (line N)`.

**`studio song create`** with a provider: an unreadable list ends with `studio.validation.name_list` (exit 5) before the request is recorded,
0 calls. A dry run ends in the same way, and `--fallback offline` doesn't replace the error. With a list the result, and the error result of a refused plan, hold `names_checked` (a number). Without a list the field is absent.
Offline the list is not read.

**Never**: a name of the list in a result, record, export, log or request, apart from the plan's own words in the reason of a refusal.
