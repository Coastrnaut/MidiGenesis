# Data model: MG-4188

## Ignored-mark entry (post.json "remarks", object form)
| field | type | rule |
|---|---|---|
| `code` | string | one of `isUnplayedControlCode`; one entry per code per song |
| `lines` | array of int | chart lines, sorted, unique, at least one |
| `count` | int | >= 0; notes (or controls) the code concerns, summed over its lines |
| `unit` | string | `notes` or `controls` |
| `message` | string | `"<code>: <count> <unit> on line(s) <l1>, <l2>"`; no chart text (FR-008) |

Order: after the MG-4253 drum-row remarks, codes in the order the chart check first gives them.

## Rebuild event "remarks" (string form)
The same `message` string, after MG-4253's strings.

## SongEntry (factory_songs)
Gains `ignoredMarks` (the newest entries' messages); the run listing adds one total line per code:
`<code>: <count> <unit> in <n> song(s)`.

## State
None: entries never add a reason; `state` of post.json is computed from reasons as today.
