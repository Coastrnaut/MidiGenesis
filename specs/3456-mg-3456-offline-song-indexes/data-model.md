# Data model

**Song index** (`<entry>/songs/index.csv`): header `path,sha256,bytes`, then one row per song.

| Field | Meaning | Rule |
|---|---|---|
| path | file relative to the entry folder | forward slashes, unique, byte-sorted; no comma, quote, semicolon, bracket or backslash |
| sha256 | hash of the file bytes | 64 lowercase hex digits |
| bytes | file size | whole number |

States of a target file in write mode: absent (written), same bytes (unchanged), other bytes (refused).
