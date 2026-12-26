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

## Lock file

`<token folder>/queue/<id>.lock`, empty, with the id of its ticket. The waiting caller makes and locks it before its first waiting
ticket appears, and the system frees the lock when the caller ends in any way. It is deleted with the ticket's end: token taken,
marked as left, place taken over, or older than 10 minutes. It stays, unlocked, when the ticket couldn't be marked as left, so that
the next call of the folder sees that nobody waits. If it can't be made or locked, the ticket has none and only the 120 s rule holds.
A caller that is killed between making its lock file and its ticket leaves an empty lock file. Nobody deletes it, and it holds nobody up.

## States

| From | Event | To |
|---|---|---|
| none | no token found, waiting call | `w` |
| none | no token found, call without waiting | `l` |
| `w` | next look | `w`, new sign of life |
| `w` | time limit reached | `l` |
| `w` | token taken | deleted |
| `w` | rename fails, the ticket is still there | `w`, old sign of life; the next look tries again |
| `w`, older than 120 s | any look | doesn't count |
| `l`, `w` with a free lock file, or `w` older than 120 s; at most 10 min | new call from the same folder in the same line | `w`, old start, new id |
| any, older than 10 min | any look of another caller | deleted, with its lock file |
| file with another name | any look | skipped, and named once per call in the output |

Age is the distance between now and the sign of life, in either direction. A clock that jumps by more than 10 minutes so deletes all tickets: waiting
callers write theirs again with the old start, a kept place is lost.

## Line in waits.log

The existing tab-separated line with the outcome `no-queue`: end time, pool, seconds waited, `no-queue`, folder, reason. Written
at most once per call, also when the caller has not waited yet.
