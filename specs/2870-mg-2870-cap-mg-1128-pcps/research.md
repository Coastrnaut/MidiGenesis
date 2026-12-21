# Research (MG-2870)

- Decision: new helper file plus hook lines in studio_song.cpp. Rationale: studio_song.cpp is edited by other slots (prompt versions, pad
  and bass guard); small hooks keep merges simple.
- Decision: hash and line count of the refused text, not the text. Rationale: results stay small; the planner already keeps the refused
  text for its repair report (MG-624). Alternative: write the text to a file (new option; not asked).
- Decision: the prerequisites come from the dispatch outcome (`would_send`, `consent_required`, `budget_refused`). Rationale: the same checks
  a real provider passes; no second implementation.
