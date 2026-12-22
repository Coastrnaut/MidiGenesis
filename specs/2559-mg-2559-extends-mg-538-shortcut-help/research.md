# Research: MG-2559

## R1 Reading of "setup retry"
Decision: the AI connection Retry of the studio window (MG-590). Rationale: it is the one setup step retried in place on the studio screen, and it hides itself while it runs (connection_status_indicator.cpp:51), which strands keyboard focus. Alternatives: Edit > Retry save (MG-342; a storage retry, not setup; menus already return focus), the start screen's connection (not the studio screen). Recorded as the smallest testable reading for the lead to confirm.

## R2 Where the previous focus comes from
Decision: `QApplication::focusChanged` recorded by the indicator. Qt has no "previous focus" query; the signal gives the widget focus came from.

## R3 Context text
Decision: the roll's existing mode text (pianoroll_raster.cpp:850-856) for the roll, the accessible name for other editors. No new wording for each panel.
