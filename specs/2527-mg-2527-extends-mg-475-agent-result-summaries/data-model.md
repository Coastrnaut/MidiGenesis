# Data model: MG-2527

## EarlierDecision
- choice: accepted | rejected | revision requested (outputOutcomeName of the decision)
- rationale: recorded text, or "no reason recorded"
- at: decision event time

## OutputLine (added fields; MG-475 fields unchanged)
- note: optional; latest non-empty MG-503 annotation note, byte for byte (a favourite-only or tag-only annotation has an empty note and shows nothing)
- bars: ascending unique bar numbers from the note's markers
- earlier: EarlierDecision list, oldest first
- supersedes: optional record hash of the direct original (rebase predecessor)
- supersededDecision: optional EarlierDecision = the original's newest decision

## Validation
- Bars: N >= 1; range N-M needs N <= M and M - N < 64; otherwise not listed.
- Outcome and counts are MG-475's (FR-006).
