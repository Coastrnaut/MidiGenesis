# Research: MG-4775

## R1. What a cut-off line is

**Decision**: a line that is a proper start of a booking line as the program writes it (fixed order of keys), after empty bytes at its end are taken away. A line of only empty bytes counts too.
**Rationale**: it can only come from a write that stopped, so it stands for exactly one booking. It holds at any place in the record, so it stays true after a later booking.
**Alternatives**: "any unreadable last line" (a foreign last line would pass, and the line would turn into damage once another line follows); marking the line (changes a person's record).

## R2. What it costs

**Decision**: one send in the total and in every share.
**Rationale**: the proof letter stands near the end of the line and is mostly missing. Counting it in one share could give a free send to another. The price is at most one send too few in the other shares.

## R3. Where the limit is checked

**Decision**: twice, with one function. The first check, before the send, gives the refusal in its usual place among the other refusals. The second, inside the lock, decides.
**Alternative**: only the second (the order of the refusals would change).

## R4. A read without the lock

The preview and the first check read without the lock. A line that is being written at that moment could look cut off for a moment and count in every share. This can only refuse too early, never too late, and the next try is right.

## R6. Where the count is kept

**Decision**: a second file beside the settings, only ever added to, with the settings log as a second witness.
**Rationale**: the settings file is written whole from the memory of each window, so an older window could write the note away. An added line can't be lost this way. The count is written after the booking: written before, a stop in between would leave a count that is too high, and proof sends would be refused for good.
**Alternatives**: a field in the settings file (see above); refusing for ever when the count is damaged (the record itself is still whole).

## R5. New wording for the owner

- `line N of proof-budget.jsonl is damaged, so the studio can't tell how many proof sends are used. Put back the whole file, for example from a backup. Sends outside a proof run still work; nothing was started`
- `proof-budget.jsonl is missing, so the studio can't tell how many proof sends are used. Put back the whole file, ...`, with `; the settings are unchanged` when a proof run was being chosen
- `proof-budget.jsonl shows fewer proof sends (5) than were counted (7); it may be an older copy. Put back the whole file, ...`
- `proof-budget-count.jsonl cannot be read, so the studio can't tell how many proof sends are used`
- In the preview: `Proof D sends left: not known (...)`, with one of the texts above.
- `the proof budget record could not be written (another program is using this log; nothing was written); nothing was started`
- In the proof D report: `Lines cut off while they were written: N; each counts as one used send of every proof`.
