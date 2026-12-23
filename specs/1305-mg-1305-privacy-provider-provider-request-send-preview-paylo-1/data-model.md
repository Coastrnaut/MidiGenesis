# Data Model: MG-1305

## FieldCategory (Qt-free)
- `id`: instructions | song_facts | title | track_names | user_name | computer_name | paths | emails | keys.
- `where`: sent | local.
- `present`: true when this request carries a value (sent) or had one removed (local).
- Rules: title and track_names are `sent` only when the policy shares them, else `local`; user_name and computer_name
  are `local` (personal terms; `present` is `report.personal > 0` for both, since the report counts them together); paths, emails and keys are `local` (redacted); instructions and song_facts are `sent`.

## PayloadPreview (added)
- `categories`: the list above, in the id order.

## Session request (gui part, in memory)
- per provider session id: the renderer of its last request and the last payload failure code. Dropped when the
  session closes; never saved.

## Payload failure notice (gui part)
- key `payload:<session id>`, source provider, severity error, action `inspectPayload` / "Show what would be sent".
