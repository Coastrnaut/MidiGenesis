# Data model: MG-4906

## Ticket

An empty file in `<token folder>/queue/`. Its name is the record:
`<pool>-<SLOTS>-<GATE_SLOTS>_<start>_<sign of life>_<w|l>_<folder key>_<id>.ticket`

| Part | Content |
|---|---|
| pool, SLOTS, GATE_SLOTS | the line it belongs to; other lines are not compared |
| start | when the caller first asked, UTC microseconds, 16 digits (text order is time order) |
| sign of life | last look, UTC seconds |
| state | `w` waits, `l` has left (gave up with exit code 2 or 3) |
| folder key | MD5 of the caller's folder path, lower case on Windows |
| id | 12 random hex digits; breaks a tie between equal starts |

## States

| From | Event | To |
|---|---|---|
| none | no token found, waiting call | `w` |
| none | no token found, call without waiting | `l` |
| `w` | next look | `w`, new sign of life |
| `w` | time limit reached | `l` |
| `w` | token taken | deleted |
| `w`, older than 120 s | any look | doesn't count |
| `l`, or `w` older than 120 s, at most 10 min | new call from the same folder in the same line | `w`, old start, new id |
| any, older than 10 min | any look of another caller | deleted |

Age is the distance between now and the sign of life, in either direction.

## Line in waits.log

The existing tab-separated line with the outcome `no-queue`: end time, pool, seconds waited, `no-queue`, folder, reason. Written
at most once per call, also when the caller has not waited yet.
