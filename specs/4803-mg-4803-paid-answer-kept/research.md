# Research: A paid answer counts as kept only once it was kept

All points come from reading the code at 3f3c5a8f05; no outside source was needed.

## R1 A second line, not a late closing line

- Decision: the closing line is written when the call ends, as today, and says whether an answer arrived; a separate line says
  that it was kept.
- Rationale: an answer can wait in the window for hours. Until its closing line is there, MG-4716 names the call as "no known
  outcome" and MG-1364 allows a resend of it, which would pay twice.
- Alternatives considered: hold the closing line back (above); rewrite the closing line (the record is append-only).

## R2 Who knows that an answer is kept

- Decision: the answer box. MG-4260 gave every received answer to it, and it already holds "applied", "kept as a candidate",
  "song in memory only", "saved file", and asks before an answer is dropped.
- Rationale: one place for both panels; a way to keep an answer that forgets to report leads to a naming, not to silence.
- Alternatives considered: marks at each place in the panels (nine places, easy to miss one).

## R3 The text is not stored

- Decision: no copy of the text.
- Rationale: MG-3655 and MG-4260 promise that the route stores no text; the encrypted transcripts are the opt-in way. They do
  not count as kept, because the studio can't show their text.
- Alternatives considered: a plain file as the Claude Code route writes (privacy change, owner's decision).

## R4 Which record the line goes to

- Decision: the transport remembers the project key of each call it sent; the panels keep the transport that sent the answer.
- Rationale: the panel names the song before each send, and the settings can put another transport in its place while an
  answer waits.

## R5 The New song with AI window

- Join for gate 13: the mark is ruling 450's `no_stored_song`; requests without a closing line are named by ruling 450 at
  every opening, so the start names only answers not kept.
- Decision (before the join): the opening line carries `unsaved_song` when the song is only in memory; the studio's next start or the next New song window names what was lost (the start: judge, 2026-12-25; a person may never open that window again).
- Rationale: that window makes a new in-memory song each time; its id never opens again, so MG-4716's per-song reading never
  reaches it. Create is the first AI action most people use.
- Alternatives considered: one fixed project id for the window (consent is per song, so one yes would then cover later songs).

## R6 Naming once

- Decision: OK marks the lost answers `told`; open calls stay as MG-4716 decided.
- Rationale: an open call can still be settled by the person (MG-4666); a lost text can't come back.

## R7 Other readers of the record

- `openCalls`, `openCallsOf`, the resend check and the call counter read `open`, `close`, `resend` by name and skip others; the
  counter takes the highest `call`, which the new line repeats. `studio proof-d` reads the Claude Code folder only.
- MG-4776 and MG-4716 are merged into this branch; the answer line is one of the known kinds of line. The resend check also reads
  the call's own reservation in the budget journal: a charged one means that it was answered (judge, 2026-12-26).
