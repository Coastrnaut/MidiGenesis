# Research: MG-3589

## R1 Request layout
- Decision: fixed section order with plain headers: VERB, SENTENCE (verbatim), BASE (revision id and score hash),
  SCOPE, LOCKS, CRITIQUE, MAPS (tempo, metre, sections, lanes with ids), SONG (chart text or MGL), FORMAT (reply rules for
  the verb). UTF-8, LF line ends, no timestamps.
- Rationale: deterministic bytes for the captured cases (FR-003); Codex 03fe6f938 lists these contents.
- Alternatives: JSON envelope (rejected: the CLI route sends plain text and the writer was trained on charts in prose
  prompts in the archived lanes).

## R2 Reply for section edit
- Decision: placement fragment with one context bar each side and a removed-events list (clarification 1).
- Rationale: Codex d40c4f92a asks for "MG Chart fragments, surrounding bars, removals and exact diff"; context bars let
  the studio detect a writer that misplaced the fragment.

## R3 Applying a fragment
- Decision: copy the pattern for the placement (MG-3573 `copyPatternForPlacement`), replace the copy's body, rebuild the
  score, then `makeScopedProposal(base, token, result, scope)` and `checkAiChartNotes`.
- Rationale: reuses the proven parity path; siblings stay byte-identical by construction.

## R4 Global change field check
- Decision: compare base and result note by note (stable ids) and per controller; any change in a field outside the
  permitted set is `ai.verb.field_not_permitted`.

## R5 Ambiguity
- Decision: a target is ambiguous when the sentence names a section label that has more than one occurrence and no
  occurrence is selected; a control conflicts when the sentence states a tempo, key or metre that differs from an explicit
  field value. Other ambiguity is left to the writer.
