# Data model: New asks before replacing unsaved changes

No new data. The decision uses the document's existing unsaved state (`dirty`) and attachment (`attached`).
Answers: 0 Save, 1 Discard, 2 Cancel (anything else is treated as Cancel).
