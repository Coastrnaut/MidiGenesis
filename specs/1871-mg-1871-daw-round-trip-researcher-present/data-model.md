# Data model: MG-1871

**Round-trip block** (`result.smf_roundtrip`, present only with `--smf-roundtrip`):

| Field | Type | Meaning |
|---|---|---|
| schema | string | `mg.studio.smf_roundtrip_metrics/1` |
| interpretation | string | `diagnostic, not quality` |
| smf_bytes | integer | size of the Standard MIDI File written in memory |
| smf_sha256 | string | sha256 of those bytes |
| changed_count | integer | rows with changed true |
| rows | array | one per registered metric, registry order |
| table | array of strings | header line, then one line per row |

**Row**: `id` (string), `original` (number or null), `reread` (number or null), `changed` (boolean: exactly one side
unknown, or both known and unequal).
