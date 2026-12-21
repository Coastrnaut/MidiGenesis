# Data model: Album bible call

## Reply of `album bible`

`{"bible": {...}}`, the bible exactly as `mg.album/1` stores it. No other field.

## Reply of `album opinion`

`{"opinion": "..."}`, 1 to 8000 bytes of valid UTF-8. No other field.

## Stored opinion (event `album.opinion`, subject: the workspace)

| Field | Meaning |
|---|---|
| `schema` | `mg.album.opinion/1` |
| `opinion` | the text |
| `provider`, `provider_class`, `is_mock` | who answered; `is_mock` is always true here |
| `album` | token of the album revision that was current |
| `bible_sha256` | hash of the bible the opinion is about |
| `request_hash` | hash of the request that was sent |

The time is the event's own time. An opinion is about the current bible when `bible_sha256` equals the hash of the present one.

## States

announced -> approved -> sent -> stored, or announced -> approved -> sent -> not used (album unchanged).
