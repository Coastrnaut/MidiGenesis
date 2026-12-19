# Data model: MG-1637

## LicenceDeclaration
| Field | Rule |
|---|---|
| reference | 1..200 bytes, no control characters |
| licence | 1..300 bytes, no control characters |
| declared_by | 1..100 bytes, no control characters |
| url | `http://` or `https://` + host, at most 2000 bytes, no spaces or control characters |
| date | `YYYY-MM-DD`, a real calendar date |

Stored as `metadata["reference_licences"]` = JSON array of objects with exactly these keys, in recorded order;
at most 64. Absent key = no declarations. A value that does not parse into valid declarations is `ws.licence.unreadable`
when read; the song still opens.
