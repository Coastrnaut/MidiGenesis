# Data model: MG-4200

`events.log` gets two new kinds, in the columns it already has:

| Kind | When | State | Last column |
|---|---|---|---|
| `no_output` | 5 minutes after the start without output; at most once for each attempt | `sending` | `factory.no_output` |
| `first_output` | the first output after a `no_output` entry; at most once for each attempt | `sending` | seconds since the start |

A cell in the answer of `factory status --json` gets one new field:

| Field | Type | When |
|---|---|---|
| `no_output_seconds` | whole number, 300 or more | the cell is `sending` with a live runner, the last of the two entries for this attempt is `no_output`, and `stream.jsonl` is missing or empty |

The value is the time now minus `started_at` of the attempt. When that is under 300, because the clock was set back, the field is left out.
`record.json`, `status.tsv` and `status.json` do not change.
