# Research: MG-603 First-run guided tour

Sources: the MG-583 register (no new source needed). R4-D02 (S1000, S1003, S996, S1005): no tutorial at first launch;
pull-style teaching; the tour is opt-in and short; once skipped it is never shown automatically again; reachable from
Help. R4-D27 / Round 3 accessibility: keyboard operable, accessible names.

## D1 Opt-in offer, offered once
- Decision: a secondary "Start a short tour" button on the first start screen while the state is not seen; closing the start screen any other way stores declined.
- Rationale: R4-D02 forbids an automatic tutorial; offering once and remembering any answer satisfies "never repeats unasked".
- Alternatives: auto-start on first launch (rejected by R4-D02); a permanent offer on every start screen (repeats unasked).

## D2 Describe-only, non-modal window
- Decision: a non-modal dialog with Back, Next/Finish and Skip tour; it changes nothing in the studio.
- Rationale: safe alongside the parallel layout work (MG-596..602), cannot trigger the provider flow, and lets the person look at the studio while reading.
- Alternatives: coach marks anchored to live widgets (fragile while the layout moves; deferred to a later feature); "show me" buttons (could trigger connection flows).

## D3 Seven steps
- Decision: start screen, Compose with AI, connect Claude or local model, generate (brief, plan, run, approve), edit, Panels tab, Review; at most 60 words each.
- Rationale: the brief's list; "at most a few action steps" per R4-D02, each one screen.

## D4 State in core
- Decision: codec and transitions in mg_core with a core-standalone check; unknown non-empty values read as declined.
- Rationale: testable in the core-only preset; conservative failure (never show unasked).
