# Research: MG-4191

## R1 Names for the major sevenths
- Decision: "I7" and "IV7".
- Rationale: the ledger and research's report use them; the vocabulary's "ii7" already means the seventh chord from the
  scale's own notes, so "7" after a numeral is the diatonic seventh, which on I and IV in major is a major seventh.
- Alternatives: "Imaj7"/"IVmaj7" (clearer to jazz readers, but a second convention in one table).

## R2 Cadence vocabulary
- Decision: unchanged.
- Rationale: the vocabulary is part of the frozen theory definitions (section 2 and the cad.type table, section 11);
  adding the four would turn not-applicable phrase ends into judged ones (V to vi7 would be judged), a value change
  for the seam metrics and the theory goldens. AC-3 allows that only as a new version.
- Alternatives: a definitions version 3 with a wider vocabulary (out of scope; a later id).

## R3 Tie-break
- Decision: keep the present table for "can it be named".
- Rationale: with the wider table, ties such as D F A C E held equally in C major with F in the bass (ii7 and IV7 fit
  equally; today ii7 wins, with the new names IV7 would) would have
  more nameable candidates, so a different chord could win, which would change the label root and quality read by
  section cadence. Keeping the present table keeps every winner.
- Alternatives: the wider table (changes winners; rejected under AC-2/AC-3).

## R4 Where the person sees the name
- Decision: the `detail` of the `unknown_chord` not-applicable entry, written only when non-empty, so outputs on songs
  without the four stay byte-for-byte the same.
- Rationale: the theory check has no separate chord-name output; the not-applicable entry is where research saw
  "unknown". The detail field exists (used by `no_key` and `unlabelled_span`) and is empty for `unknown_chord` today.
- Alternatives: a new key on the entry (a schema change); a new command (out of scope).

## R5 Which span names the detail
- Decision: the penultimate span if it is one of the four, else the final span; empty when neither is.
- Rationale: one detail per entry; the order follows the checker's own reading order.
