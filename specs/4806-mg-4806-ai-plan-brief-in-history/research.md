# Research: MG-4806

## R1 Where the entry is written

- Decision: where the draft is saved, before the lock and connection checks.
- Rationale: one step, "no record, no request" holds for every later path, and it matches "Plan song".
- Alternatives: right before the request; then a question stopped by a lock is not listed, but the brief would be saved twice.

## R2 The limit

- Decision: `recordPrompt` counts entries that are not erased.
- Rationale: its text tells the person to delete entries. Today deleted ones still count, so a full history would stop "Ask AI for a plan" in that song for good.

## R3 The tab is out of date

- Decision: read again in `showEvent`.
- Rationale: the tab is read when it is built, after a search and after a deletion. "Plan song" has the same gap today.
