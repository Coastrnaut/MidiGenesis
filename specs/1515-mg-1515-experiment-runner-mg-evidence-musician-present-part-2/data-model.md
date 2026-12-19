# Data model: Failed run cause class (MG-1515)

### Run report `mg.evidence.run_report/1`

| Field | Type | Rule |
|---|---|---|
| songs[].song, .state | text | state from checkRecord |
| .class | text | none, refused_by_model, spend, rate_limit, timeout, malformed, uncertain, interrupted, held, not_sent, record_broken, other |
| .code, .message | text | from the last result's failure (empty when none) or the record problem / held reasons |
| .repair_tried | bool | repairs > 0 |
| .repairs | number | repair events plus repair sends |
| .last_repair_outcome | text | ok, refused, failed, timeout, uncertain, none, recorded, or empty when no repair |
| counts | object | songs per class |
