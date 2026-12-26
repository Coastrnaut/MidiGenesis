# Data model: MG-4776

No stored format changes.

## Record of requests (`calls.jsonl`)

| Line | Meaning here |
|---|---|
| schema `mg.studio_api_call/1`, `event` one of open, close, resend, `call` a whole number | a record, read as before |
| whole last line without a line end | a record |
| empty line | counted in the numbering, otherwise passed over |
| anything else | damaged |

## OpenCallsRead

- `damagedLines`: numbers of the damaged lines, from 1, in order. Replaces `unreadableLines`.
- `calls`, `folderUnreadable`: as in MG-4716.

## May a resend go?

| State of the record | Answer |
|---|---|
| can't be read | `route.api.resend_record_damaged` |
| no open line of the call found, a damaged line exists | `route.api.resend_record_damaged` |
| no open line found, no damage; or the call is closed | `route.api.resend_not_uncertain` |
| the open line has another key or none | `route.api.resend_no_key` |
| a resend of the call is recorded | `route.api.resend_used` |
| a damaged line after the open line | `route.api.resend_record_damaged` |
| otherwise | goes, and is asked again when its line is written |
