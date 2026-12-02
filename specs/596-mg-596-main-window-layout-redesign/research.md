# Research: MG-596 Main window layout redesign

No new external sources: the design was researched in MG-584 (docs/round4/ux/information-architecture.md, sources S380,
S381, S382, S383, S388, S723) and MG-583. Decisions below are implementation decisions from the source tree.

## D1 Pages over the existing workspaces
- Decision: keep `Workspace` (5 values, persisted ids, action names); add `StudioPage` as a mapping.
- Rationale: saved values, view sessions (MG-404), journeys and 20+ tests use the workspace ids; S383 (layout state by
  object name) favours stable names.
- Alternatives: a 4-value enum with a migration (rejected: churn, risk to view sessions and keyboard journeys).

## D2 Review sections as a tab widget holding the old pages
- Decision: `reviewSections` QTabWidget with "analyze" (overview) and "history"; MG-600 adds more via the API.
- Alternatives: stacked sections with buttons (rejected: tabs are keyboard accessible by default, Ctrl+PgUp/PgDn).

## D3 Panels stay QDockWidgets; pages choose their visibility
- Decision: page table in the core (as MG-395), runtime additions through StudioPages.
- Rationale: MG-399/MG-402 fold and layout machinery keeps working; object names stable.
- Alternatives: embedding panels into page widgets (rejected: breaks saved layouts, folds, F6 regions).

## D4 Catalogue embedded in mg_core
- Decision: configure-time byte array as the MG-410 tokens, parsed with mg::Json.
- Rationale: one source for names/help (rule 6 of the IA); no runtime file reads.

## D5 Create page
- Decision: AI card first (opens MG-592 flow in the AI composer, the same call the start screen makes), offline form
  beside; AI composer dock in the Create layout at the professional level (at Simple the card opens it, so the Simple Create page keeps the window width for the card and the offline form at 1280x720, as before MG-596).
- Alternatives: moving the flow panel out of the composer tabs (rejected: breaks MG-592 tab selection logic).

## D6 Layout version 596
- Decision: discard 399 dock states once so stale arrangements do not hide page panels.
