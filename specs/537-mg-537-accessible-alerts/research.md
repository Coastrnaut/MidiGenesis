# Research: MG-537 Accessible alerts

## Decision 1: announcement events, not focus

- Decision: `QAccessibleAnnouncementEvent` (Qt 6.8+, S714) with Polite or Assertive politeness raised on the status
  bar; fallback NameChanged. Focus is never moved and no dialog opens.
- Rationale: WCAG 4.1.3 status messages (S608 via MG-525) — status changes are conveyed to assistive technology without
  receiving focus; MG-525 uses the same pattern for transport.
- Alternatives: modal message boxes (steal focus, block work); only changing the badge text (no event for a person
  in another panel).

## Decision 2: assertive only for errors

- Decision: save failures and provider/network errors are assertive; approval counts and recovery are polite.
- Rationale: errors that risk losing work interrupt; informational changes wait for a pause.

## Sources

- S714 Qt QAccessibleAnnouncementEvent class (Qt 6.8+).
- S608 WCAG 2.2 Understanding SC 4.1.3 (MG-525), S609 QAccessible class (MG-525).
