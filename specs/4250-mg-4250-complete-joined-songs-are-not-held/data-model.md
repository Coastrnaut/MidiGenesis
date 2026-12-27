# Data model: MG-4250

## `joined` in an attempt's record.json

| Field | When | Meaning |
|---|---|---|
| `bar_rule` | taken by the rule | true, as before |
| `bar_rule_version` | the rule judged the song, taken or held | 3; 2 in records of the build before the change for `PAT` lines; missing in older records |
| `note` | held | when the bar rule holds the song it begins with "bar rule 3: " (2 in records of version 2) |

## `completion` in `factory status --json`

| Field | Meaning |
|---|---|
| `joined_not_accepted` | how many of the `delivered` songs were joined from several replies and not accepted by a person; 0 without such songs |

It is counted from the last attempt of each song when the status is read: `joined.resolved` is true, `joined.seams` is not empty, and neither the record nor
`acceptance.json` names a person. Nothing is stored for it.

No stored record is changed. `acceptance.json` and the filed song record keep their fields.

## The count of a pattern at a line

| Value | Source |
|---|---|
| bars written | the reader's number of bars of the pattern, read up to the line before |
| last `BAR` number | the lines themselves |
| something between | any line of the pattern after the last `BAR` line that is not blank and not a comment |
