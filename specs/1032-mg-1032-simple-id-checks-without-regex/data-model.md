# Data model: MG-1032

## Simple id grammars

| name | prefix | digits | count | other |
|---|---|---|---|---|
| session id | `s_` | lower hex | 32 | |
| project id | `p_` | lower hex | 32 | |
| candidate id | `c_` | lower hex | 32 | |
| sha256 digest | (none) | lower hex | 64 | |
| feature id | `MG-` | decimal ASCII | 3..18 | no leading `0` when more than 3 digits |
| experiment id | `E` | decimal ASCII | 2..3 | no leading `0` when 3 digits |

All: whole string, bytes only, no trim.

## Holdout hash record (unchanged format)

Lines `<64 lower hex>  <briefs|sidecars|songs>/<name>` (name: `[A-Za-z0-9._-]+`, not `.` or `..`), then `set <64 lower
hex>`, then a final newline; no CR; at least one entry line; paths sorted, unique; set hash = sha256 of the entry lines
joined by `\n`.

## Schema pattern bound outcomes

| condition | outcome |
|---|---|
| pattern > 256 bytes | `mgl.jsonschema.unsupported` "pattern is longer than 256 characters" |
| back-reference or repeated group of only repeated atoms | `mgl.jsonschema.unsupported` "pattern may take unbounded time" |
| not valid ECMAScript | `mgl.jsonschema.unsupported` (today's message) |
| value > 4,096 bytes | `mgl.jsonschema.pattern_bound` "value is longer than 4096 bytes for a pattern check" |
| no match | `mgl.jsonschema.pattern` (today's message) |

## Purpose table row (existing format)

`file<TAB>digest<TAB>purpose<TAB>reviewer`; the purpose of a retained pattern states its input bound.
