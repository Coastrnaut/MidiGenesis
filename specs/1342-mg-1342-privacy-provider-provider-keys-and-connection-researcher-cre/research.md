# Research: MG-1342

## R1. Where the stop goes
- Decision: the tool loop's existing `stopAfterTool` (toolloop.h:88-90), set by the workflow from a harness-supplied
  `acceptedDraftOf`.
- Rationale: the loop already ends cleanly there (MG-1953 uses it); the workflow owns the answer; the harness owns
  what "accepted" means for its own check tool.
- Alternatives: making the check tool itself end the loop through its outcome (ToolOutcome has no stop field; adding one
  changes every tool; rejected); parsing the transcript afterwards (the extra request would already be sent; rejected).

## R2. One validation per received answer
- Decision: run `checkDraft` once on the accepted bytes. The tool's own check is a tool call, not a harness validation;
  counts stay comparable with the P+ arm (MG-1144 FR-001, full_song_workflow.cpp:598-599).

## R3. The CLI backend
- Decision: refuse `--accept-on-check yes` with the CLI backend: its `toolLoopRunner` runs the whole loop in one Claude
  Code process (full_song_workflow.h:150-154), so no stop between turns is possible; accepting there would be untrue.

## R4. Records
- Decision: `answer_source` gets the value `check` (today `checkpoint` or `provider`, fullsong_records.cpp:457) and a
  `from_check` order number, only on such attempts; `accept_on_check: true` in result.json only when on.

## R5. AC-1 out of scope
- Decision: not part of this feature. Research (2026-12-22): arm D is not needed now. The lead moved AC-1 to MG-4212
  (parked). The register entry "Arm D and the continuity oracle: held" (docs/lab/engineering/backlog.md) is unchanged.
