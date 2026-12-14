# Contract: chart project (include/midigenesis/workspace/chart_project.h)

- `chartEnvelope(text, dialect, writer, options)` → envelope; errors: chart.project.writer, chart.expand.* (build codes), ws.envelope.*.
- `importChart(service, branch, text, dialect, writer, caller)` → commit result; a person's import (Actor with fileImport), kind manual_edit, reason "MG Chart import".
- `chartSourceOf(score)` → text; error chart.project.no_source.
- `setPlacementOption(text, dialect, placementId, key, value)` → new text; errors chart.project.no_occurrence, chart.project.option (key not up/vel).
- `copyPatternForPlacement(text, dialect, placementId)` → {text, name}; error chart.project.no_occurrence.
- `commitChartEdit(service, branch, newText, caller)` → commit result; kind manual_edit; errors of chartEnvelope and commit.
- `checkAiChartNotes(base, proposed, kind, caller)` → ok or ws.service.ai_notes_protected ("change would overwrite N AI-written note(s) (first: <event>); propose it for the person to accept").
