# Research: MG-3450 personal details in the brief

## R1 Detection method
- Decision: cue and lexicon rules (relationship cues, titles, "named"; a health lexicon; "live(s) in"/"born in"
  places and street addresses; e-mail and phone patterns), hand-written scanning without regular expressions.
- Rationale: offline, explainable, testable with planted fixtures; the constitution forbids neural models in scope and
  the repo avoids regex in readable code paths (the secret scanner MG-1031 is also hand-written).
- Alternatives: named-entity model (out of scope, no models); capitalised-word heuristic alone (flags song titles,
  section names and genres: false alarms on clean briefs).

## R2 Where the check runs
- Decision: in `sendOnce`, before the sent event; prepare puts the scan on the `PreparedSend`.
- Rationale: one send path covers brief and write; a caller that skips the question is refused (as MG-3449 does in
  every transport).
- Alternatives: only in the GUI (no defence in depth); in the transport (the transport sees request text, not the
  sentence).

## R3 Binding and carry-over
- Decision: Keep is recorded as the sentence sha256 in `Run.personalKept`; the Write of the same sentence is not asked
  again (clarification 1).
- Alternatives: ask per send (two questions for one sentence; teaches blind Keep).

## R4 Sanitise
- Decision: replace flagged spans from last to first by the suggestion; the result is re-scanned at prepare and has no
  findings (placeholders hold no cue words). For Write, the approved brief's sentence is replaced and the editor shows it.

## R5 Existing reuse
- `secret_scan.h` e-mail pass is internal to redaction and replaces text; the scanner needs spans, so it has its own
  small e-mail and phone readers, same rules (local@domain.tld; 7+ digits with spaces, dots, dashes, parentheses, +).
