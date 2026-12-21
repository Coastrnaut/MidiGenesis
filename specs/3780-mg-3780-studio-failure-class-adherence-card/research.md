# Research: MG-3780

## R1. Classify by code
- Decision: ordered code rules (spec Clarifications); unknown -> Generation failed.
- Rationale: codes are stable (core Error.code); messages are free text and change. The provider retry policy
  (MG-372 classifyFailure) works on provider failure objects, not on the compose job's Error, so it is not reused.
- Alternatives: the MG-1077 recovery catalogue (brief refusals and exports; no "shorten" class).

## R2. Where the class shows
- Decision: MainWindow::startComposeJob, the one place every studio compose job (dialog, Simple page, AI routes)
  finishes.

## R3. Card equality with the CLI
- Decision: the card parses the JSON of `analysis::briefAdherenceJson(adherenceBriefFromJson({"prompt": text}), song)`,
  the call `midigenesis adherence <song> --prompt <text>` makes; the test runs the real CLI on the saved song and
  compares item by item.
