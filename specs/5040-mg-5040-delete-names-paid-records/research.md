# Research: MG-5040

## Delete or name

- **Decision**: name.
- **Rationale**: the cost limit adds up the budget journals of all songs. Without them the person can spend more than the limit. Without `calls.jsonl` a request with no known end disappears, and the song's next paid send is refused (MG-4776 FR-016).
- **Alternatives considered**: delete everything (breaks the limit); delete only closed calls (the cost of these calls is lost, and it rewrites a record); delete Claude Code's answers in the same step (the button's question doesn't ask for that; a new action needs its own question).

## Which folders

- **Decision**: `claude-api/projects/<projectKey>` and `claude-cli/projects/<song id>`.
- **Rationale**: `ApiVerbRoute::projectDir` and `CliRouteVerbTransport::projectDir` write there, with the id that the AI panel sets. The record of rights to imported songs is in the same folders.

## What counts as "holds records"

- **Decision**: one regular file is enough; the song's title file alone doesn't count. An error while looking counts as "holds records".
- **Rationale**: an empty folder is no record; unknown must not read as "nothing stays".
