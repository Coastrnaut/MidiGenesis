# Contract: send rights on every route (MG-4036)

## Codes (nothing is sent; no layer below the check runs)

| Code | Where | When |
|---|---|---|
| `send.rights_unconfirmed` | provider chain, MCP host start, verb transports | imported material without a confirmation for its song |
| `consent.rights_required` | consent gate | imported material without a song confirmation, whatever network grant |
| `send.rights_declined` | contextual action dialog, composer session | the person answered No or closed the question |
| `send.rights_record_failed` | every way | the confirmation line could not be written |
| `studio.consent.send_rights_unconfirmed` (exit 8) | `studio critique run --provider local:qwen`, `studio critique s5a --song` | imported song without `--send-rights-confirmed` |

## Flags

- `midigenesis_ws studio critique run ... --send-rights-confirmed` and `studio critique s5a ... --send-rights-confirmed`.
- `midigenesis_ws mcp --project DIR --send-rights-confirmed`; without it an imported song gives exit 2 and the line
  `midigenesis_ws_mcp: send.rights_unconfirmed: ...` on standard error.

## Record line (song form)

`{"schema":"mg.send_rights/1","origin":...,"score_hash":...,"song_key":...,"statement":"send-rights-v1","route":...,"at":...}`
GUI: appended to `<studio data folder>/send-rights.jsonl`. Command line and MCP host: one line on standard error,
prefixed `send-rights: `.

## Source marker

Each `src/**/*.cpp` file that names `ProviderChainOptions` (except src/qt/provider_factory.cpp) holds at least one line
`// MG-4036 send-rights: <kind>: <reason>` with kind `material` (the file must use `sendrights::`), `checked-by <path>`
(that file must use `sendrights::`) or `no-opened-song`.

## Unchanged

Own-song request text, call records, consent records, the MG-3449 verb question and its record form, stored projects.
