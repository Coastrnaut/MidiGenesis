# Data model: MG-4776

The record of requests keeps its format. A new file `song.json` beside it holds the song's title.

## Record of requests (`calls.jsonl`)

| Line | Meaning here |
|---|---|
| schema `mg.studio_api_call/1`, `event` one of open, close, resend, answer (MG-4803), `call` a whole number | a record, read as before |
| schema `mg.studio_api_call/N` with N above 1, or schema `/1` with any other event word | written by a newer version |
| whole last line without a line end | a record |
| empty line | counted in the numbering, otherwise passed over |
| anything else | damaged |

## OpenCallsRead

- `damagedLines`: numbers of the damaged lines, from 1, in order. Replaces `unreadableLines`.
- `newerLines`: numbers of the lines that a newer version wrote, from 1, in order.
- `calls`, `folderUnreadable`: as in MG-4716.

## May a resend go?

| State of the record | Answer |
|---|---|
| can't be read | `route.api.resend_record_damaged` |
| no open line of the call found, a damaged line exists | `route.api.resend_record_damaged` |
| no open line of the call found, no damage, a newer version's line exists | `route.api.resend_record_newer` |
| no open line found, neither of them; or the call is closed or has an answer line | `route.api.resend_not_uncertain` |
| the open line has another key or none | `route.api.resend_no_key` |
| a resend of the call is recorded | `route.api.resend_used` |
| a damaged line after the open line | `route.api.resend_record_damaged` |
| a newer version's line after the open line | `route.api.resend_record_newer` |
| otherwise | goes, and is asked again when its line is written |
