# Data model: MG-4250

## `joined` in an attempt's record.json

| Field | When | Meaning |
|---|---|---|
| `bar_rule` | taken by the rule | true, as before |
| `bar_rule_version` | the rule judged the song, taken or held | 2; missing in records from before this change |
| `note` | held | when the bar rule holds the song it begins with "bar rule 2: " |

No stored record is changed. `acceptance.json` and the filed song record keep their fields.

## The count of a pattern at a line

| Value | Source |
|---|---|
| bars written | the reader's number of bars of the pattern, read up to the line before |
| last `BAR` number | the lines themselves |
| something between | any line of the pattern after the last `BAR` line that is not blank and not a comment |
