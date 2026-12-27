# Contract: task cards extension (MG-2524)

## Unreadable result row (card text line)
`last result: unreadable (<code>) <record>`; in `results`, one entry per unreadable candidate with the same text.

## Grouped view text
```
Whole song (1 task, 0 done)
  <card title>
Verse 1, bars 5-12 (2 tasks, 1 done)
  <card title>
  <card title>
Other regions (1 task, 0 done)
  <card title>
```
Empty: `No tasks in this session`.

## Invariants
- Readable cards are byte-identical to MG-468's output.
- Nothing is written to the store.
- No provider call.
