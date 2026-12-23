# Data model: MG-4369

## repeats (beside `isolation`; in the cell record, the factory's attempt record, the lane plan and lane records)

| Field | Type | Meaning |
|---|---|---|
| limit_requested | integer | the number passed to Claude Code: 0 |
| limit_confirmed | boolean | false until a real, approved start has shown what 0 does |
| count | integer | `system/api_retry` lines in the stream (records of a send only) |
| lines | array of {attempt, error, status} | one per line; status null when none |
| not_passed | array of names | variables of the person's own that were not passed (names only) |

Absent: not measured (every record from before this feature). The lane plan holds only limit_requested and limit_confirmed.

## network (only when the send ended with a network fault)

| Field | Type | Meaning |
|---|---|---|
| came_back | "nothing" / "text" / "usage" | what had come back before the break |
| shape | "error_mark" / "no_result" | which structure found it (FR-009 A or B) |
| processed | "unknown" | always; never repeated by itself |

## Factory attempt

New class `network`, state `uncertain`, failure code `cli.network`; the run pauses like a rate limit and goes on with the cells
not yet sent; the cell is sent again only by the person's "again".

## Stream record (mg.claude_cli.stream_record/1)

Gains `repeats` (count, lines) and `network`; `unknown_events` no longer counts `system/api_retry` lines.
