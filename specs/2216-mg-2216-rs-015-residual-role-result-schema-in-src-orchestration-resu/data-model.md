# Data Model: MG-2216

## Claim (role result /2, `claims[]`)
| field | type | rule |
|---|---|---|
| text | string, required | 1..500 bytes after the check; cleaned |
| evidence | string, required | 1..500 bytes; cleaned |
| bar | integer, optional | 1-based; inside the task scope |
| track | string, optional | <= 64 bytes; a sent track name inside the task scope |

At most 64 claims. Unknown claim fields are refused (closed object).

## IngestResult (existing, extended)
- `claims`: vector of Claim (text, evidence, bar or none, track or empty), in input order; empty when quarantined or when the result is /1.
