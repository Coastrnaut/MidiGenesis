# Data model: MG-5375

Nothing new is stored. All attempts of a song count, never only the last one.

| Group | Rule |
|---|---|
| sent | at least one attempt with a readable record says that the program started and how it ended, or has an answer or an amount |
| unsent | not sent, the records of the run are complete, and there is no attempt, or every attempt from 1 to the last was surely refused before its start |
| uncertain | everything else: a start without an end; a missing or unreadable record; a gap in the attempts; a running attempt; no trace, but the records of the run are incomplete |

Each song of the plan is in exactly one group. When in doubt, it is uncertain.

The records of a run are complete when `status.json` is readable and names a state, and either

- `events.log` is readable, its last line is whole, no start in it is unnamed, every attempt folder has its line (except one whose record says `sent` false), and the last `runner_start` has its `runner_end` (not asked of the run that makes the list itself), or
- the folder was never run: the state is "planned", and there is no `events.log`, no `runner.epoch` and no attempt.

While another run holds the folder there are no groups: the answer is "in use".

The record of an attempt that was surely refused before its start gets `cost_usd_eq` 0, `budget.settled` true and `sent` false. These fields exist. The records of the song's other attempts aren't touched.
