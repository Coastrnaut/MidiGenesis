# Research: MG-3941

## R1 Where the listing comes from
- Decision: a host-provided source returning the core listing and the request's context for the dialog's current
  sharing choices.
- Rationale: the dialog must stay I/O-free (MG-487 renderer rule) and does not know the song or scope; the same
  pattern as the existing renderer.
- Alternatives: parse the context out of the wire body (provider-specific formats, fragile); pass a fixed listing
  (would not follow the sharing toggles, spec FR-005).

## R2 Checking the listing
- Decision: run the core `checkExcludedBars(listing, context, songBars)` on every render; any failure disables Send.
- Rationale: the core check exists so a preview cannot name a sent bar as withheld (MG-2531); fail closed matches the
  offline/consent rules.
- Alternatives: show the list with a warning but keep Send (rejected: a wrong privacy list must not be approvable).

## R3 Wording
- Decision: rows "<bars>: outside the selection", "<track>, <bars>: private track", "<track>, <bars>: private region";
  the summary line is the core text unchanged.
- Rationale: the core text is already the plain-language sentence; rows add the per-range view the ledger asks for.

## R4 Scope of wiring
- Decision: the dialog interface plus its offscreen test; no studio flow sends a scoped context through this dialog
  today (the provider studio sends whole-song requests), so no caller changes.
- Rationale: wiring a caller would mean a new scoped request flow, outside this feature.
