# Research: MG-2639

## R1 Where the evidence comes from
- Decision: record it in the compiler at the existing MG-673 check (same cadence points, same per-cell check), and
  resolve section, phrase and chords from the compiler's arrangement and chord spans; the local key from the compiled
  song's key and key changes at the cadence bar.
- Rationale: the evidence then names exactly what the warning judged; nothing is recomputed differently.
- Alternatives: a separate analysis over the compiled song (rejected: it cannot know the declared cadence type or the
  plan's chord text).

## R2 The deciding note
- Decision: factor the note selection of `cadenceMet` into `cadenceDecidingNote`; `cadenceMet` keeps its results.
- Rationale: one rule, two readers; the evidence cannot disagree with the check.

## R3 Phrase number
- Decision: within a section, the 1-based count of cadence points of the same harmony from the section start up to and
  including this one (a 4-bar harmony in an 8-bar section gives phrases 1 and 2).

## R4 Interface footprint
- Decision: no schema literal, no CLI option and no MCP field in part 1 (interface index unchanged); a JSON renderer is
  provided for later callers.
