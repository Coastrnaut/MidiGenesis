# Research: MG-586 Start screen

Onboarding research for Round 4 belongs to MG-583 (running in parallel, source IDs outside this feature). This feature
reuses existing, already-recorded project decisions; no new external source is cited here.

## Decision 1: Dialog over the shell, not a shell page

- **Decision**: window-modal `QDialog`.
- **Rationale**: MG-584 reorganises the shell's tabs/pages in parallel; a dialog keeps files disjoint, gives standard
  focus/Escape behaviour and a clear screen-reader role ("dialog" with a title).
- **Alternatives**: a sixth workspace page (conflicts with MG-584 and the 5-workspace switcher contract MG-393); an
  overlay widget (custom focus trapping, more accessibility work).

## Decision 2: Connection seam

- **Decision**: abstract `AiConnectionFlow` registered on StudioShell; default `UnavailableConnectionFlow` reports
  `not_configured` honestly.
- **Rationale**: MG-587 (Claude key paste) and MG-589 (local detection) are built in parallel; they implement the
  interface; nothing fake ships.

## Decision 3: Action counting

- **Decision**: count every discrete key press sent by the test (Tab, Enter, Alt+mnemonic, mock confirm) from the first
  shown frame to the composing state; pointer events are counted too and must be 0 (MG-539 pattern).
- **Rationale**: stricter than counting only activations; measurable by automation. It is not a usability study
  (constitution VI).

## Decision 4: Recent list

- **Decision**: new per-user list (no existing MRU in the studio); Qt-free codec in `mg::shell`.
- **Alternatives**: the library database (MG-library) lists exported projects, not workspace folders.
