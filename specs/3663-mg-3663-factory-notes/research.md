# Research: MG-3663

## R1: Source of truth
- Decision: notes come only from record.json and events.jsonl, after `checkRecord` passes.
- Rationale: AC-2 (generated from the record, never hand-edited); a broken log must not produce notes.
- Alternatives: reading the chart or MIDI again (rejected: the post-step already records the measured facts; reading files twice could disagree with the record).

## R2: Listening as an event
- Decision: a new kind `listen`, person authors only, with `data.text` (1-2000 characters) and optional `data.where` (up to 200).
- Rationale: AC-2 says a person's listening note is a recorded event; a tool or agent never listens.
- Alternatives: a `decision` event (rejected: a decision needs rule and value, which is the wrong shape).

## R3: Quality words
- Decision: a fixed list of phrases, case-insensitive, matched on word boundaries, applied to tool-written text only.
- Rationale: the owner's rule against quality claims from metrics; a person's own words are their judgement.

## R4: Time
- Decision: EST from the recorded UTC (`estOf`), never the clock.
- Rationale: byte-stable output (FR-008), and the owner's rule that times are given in EST.

## R5: Layout
- Decision: plain text, one fixed order, empty lists left out, and two-space bullets `  - `.
- Rationale: easy to read in any editor, and stable to compare.
