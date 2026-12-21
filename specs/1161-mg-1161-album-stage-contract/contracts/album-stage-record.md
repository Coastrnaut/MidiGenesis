# Contract: `mg.album.stage/1`

Canonical JSON text: sorted keys, no spaces. `sha256` is the SHA-256 of the same text without the `sha256` field.

| Refusal | When |
|---|---|
| `album_stage.truncated` | the text does not parse, or a required field is missing or has the wrong type |
| `album_stage.duplicate_bible` | `bible` twice, or a `bible` inside a song receipt |
| `album_stage.duplicate_field` | another field twice |
| `album_stage.unknown_version` | `schema` is not `mg.album.stage/1`; the message names it |
| `album_stage.missing_bible` | no `bible` |
| `album_stage.digest_mismatch` | the stored `sha256` is not that of the body |
| `album_stage.other_bible` | a receipt names another bible |
| `album_stage.not_canonical` | any other difference from the canonical text |

Nothing is returned from a refused record. The seam tempo rule is "album tempo band".
