# Data model: MG-3589

- **Verb**: `create` | `ask` | `section_edit` | `global_change`.
- **VerbScope**: section_edit → `occurrenceId`, `laneIds[]`, `beginTick`, `endTick` (half-open, begin < end);
  global_change → `permittedFields[]` from {pitch, velocity, length, timing, program, controllers}; ask/create → none.
- **VerbRequest**: verb, sentence (<= 4000 chars, verbatim), baseRevision, baseScoreHash, scope, locks, critique
  ("none" when absent), text (bytes), textSha256. Built only after every question is answered.
- **VerbQuestion**: kind (`ambiguous_target` | `conflicting_control`), choices[]; at most one shown at a time.
- **VerbReply**: rawSha256, kind (`chart_song` | `fragment` | `chart_full` | `text` | `decline`), diagnostics[].
- **VerbPreview**: candidateId, changedNotes (added/removed per lane), boundary state at begin/end (sounding notes,
  pedal, bend), conflicts[], unmetClauses[], notChecked[].
- **VerbOutcome**: `applied(versionId)` | `cancelled` | `refused(code)` | `declined` | `answered` (ask); callRecordId.

States: draft → (question)* → previewed-request → sending → reply-checked → previewed-result → applied | cancelled |
refused.
