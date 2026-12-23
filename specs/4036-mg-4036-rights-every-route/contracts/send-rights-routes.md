# Contract: send rights on every route (MG-4036)

## Codes (nothing is sent; no layer below the check runs)

| Code | Where | When |
|---|---|---|
| `send.rights_unconfirmed` | provider chain, MCP host start, verb transports | imported material without a confirmation for its song |
| `consent.rights_required` | consent gate | imported material without a song confirmation, whatever network grant |
| `send.rights_declined` | contextual action dialog, composer session | the person answered No or closed the question |
| `send.rights_record_failed` | every way | the confirmation line could not be written |
| `studio.consent.send_rights_unconfirmed` (exit 8) | `studio critique run --provider local:qwen` | imported song without `--send-rights-confirmed` |

## Flags

- `midigenesis_ws studio critique run ... --send-rights-confirmed`.
- `midigenesis_ws_mcp --workspace DIR --send-rights-confirmed`; without it an imported song gives exit 2 and the line
  `midigenesis_ws_mcp: send.rights_unconfirmed: ...` on standard error.

## Record line (song form)

`{"schema":"mg.send_rights/1","origin":...,"score_hash":...,"song_key":...,"statement":"send-rights-v1","route":...,"at":...}`
GUI: appended to `<studio data folder>/send-rights.jsonl`, with `"import_mark":...` when the song has an import mark. Command
line and MCP host: one line on standard error, prefixed `send-rights: `; these have no import mark. `origin` is the song's
`source`, or `unknown` when that is empty or cannot be read.

## Last sentences of the question

| Way | Sentences |
|---|---|
| W1 (the AI verbs tab) | "Nothing is sent unless you choose Yes. You are asked again for each send." |
| W2, W3 (AI actions in the editors, composer session) | "Nothing is sent unless you choose Yes. Your Yes covers this song for the AI actions in the editors and for composer sessions, with any AI you connect, until you close MidiGenesis. The AI verbs tab still asks for each send. You are asked again after another import, and in a version that MidiGenesis cannot match to this import." |

## Source marker

Each `src/**/*.cpp` file that names `ProviderChainOptions` (except src/qt/provider_factory.cpp), starts an MCP server
(`McpServer server(`) or sends through the studio host's local model (`localModel(`) holds at least one line
`// MG-4036 send-rights: <kind>: <reason>` with kind `material` (the file must use `sendrights::` or assign `.material =`), `checked-by <path>`
(that file must use `sendrights::`), `no-opened-song`, or `unmarked-plan` (the way hands out only song plans, which
carry no import mark today; MG-4320). Every `unmarked-plan` way is printed as
`send-rights-routes: does not ask (unmarked plans, MG-4320): <path>: <reason>` (today src/cli/studio/studio_critique_s5a.cpp
and src/mcp/main.cpp).

## Unchanged

Own-song request text, call records, consent records and stored bytes, the MG-3449 verb question and its record form, stored
projects.
