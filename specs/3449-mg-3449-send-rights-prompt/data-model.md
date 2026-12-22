# Data model: MG-3449

## Material (on every verb request)

| Field | Type | Rule |
|---|---|---|
| origin | text | "" for own material; `smf-import` or `song-text-import` for imported material |
| scoreHash | text | the request's base score hash ("" for Create) |

Set by request preparation from the song; the caller never sets it. `imported()` is true when origin is not empty.

## Confirmation (optional, on a request)

| Field | Type | Rule |
|---|---|---|
| requestTextSha256 | hex text | must equal the request's text sha256 |
| statementVersion | text | `send-rights-v1` |
| at | integer | Unix seconds of the answer |

Present only after the person answered Yes for this request.

## Record line `mg.send_rights/1` (send-rights.jsonl)

Seven keys (the JSON writer puts them in sorted order): `at`, `origin`, `request_sha256`, `route`, `schema`, `score_hash`, `statement`. No notes, no
request text, no key. One line per Yes that reaches a transport.

## State

prepared (own) -> sent as before. prepared (imported) -> question -> No: refused `send.rights_declined` | Yes: carries
confirmation -> transport check -> record written -> route (its own consent and guards) -> call or refusal.
