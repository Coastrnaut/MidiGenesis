# Data model: MG-1024

## Json::Limits (extended)

| Field | Default | Meaning |
|---|---|---|
| maxBytes | 64 MiB | unchanged |
| maxDepth | 128 | unchanged |
| maxElements | 10,000,000 | unchanged |
| strictIntegers | false | refuse integer literals outside int64 (`json.int_range`) |
| strictUtf8 | false | refuse invalid UTF-8 in strings and keys (`json.utf8`) |

## Outcomes table (hand fixtures)

| Input | Default parse | Strict parse | asIntExact |
|---|---|---|---|
| `9223372036854775807` | Int 9223372036854775807 | same | 9223372036854775807 |
| `9223372036854775808` | Double 9.223372036854776e18 | `json.int_range` at offset 0 | (default) `json.not_int` |
| `-9223372036854775809` | Double | `json.int_range` at offset 0 | (default) `json.not_int` |
| `1.5` | Double 1.5 | same | `json.not_int` (asInt = 1) |
| `1e3` | Double 1000 | same | `json.not_int` |
| `"x"`, `null` | unchanged | unchanged | `json.not_int` |
| `{"a":1,"a":2}` | `json.duplicate_key` | same | n/a |
| `"\xC3\x28"` | accepted | `json.utf8` at offset 1 | n/a |
| `"\xED\xA0\x80"` | accepted | `json.utf8` at offset 1 | n/a |
| `"\xC0\xAF"` | accepted | `json.utf8` at offset 1 | n/a |
| `"\xC3\xA9"`, `"\xF0\x9F\x8E\xB5"` | accepted | accepted, dump byte-identical | n/a |

Offsets are byte offsets in the parsed text (the string's opening quote is at 0, so its first content byte is 1).

## Error codes

`json.int_range`, `json.utf8` (MG-1023), `json.not_int` (appended here).
