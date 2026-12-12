# Research: MG-1227

## R1 Which tools carry note events
- Decision: `song.notes` only (one constant list `kNoteEventTools`).
- Rationale: src/orchestration/song_tools.cpp: `song.notes` is the only song read tool that returns note events; the
  others return summaries, harmony, sections, motifs, plan, metrics or a draft check. Registry entries in role sets
  are generation/analysis tools that take parameters, not the song's notes.
- Alternatives: a tool-spec flag per song tool (more churn for one tool; can be added later behind the same function).

## R2 Where to enforce
- Decision: where the tool list is built (RoleToolSession::clientTools and mcp::buildRoleClientTools).
- Rationale: AC-1 fails a UI-only hide; every route builds tools through one of these two functions.
- Alternatives: wrapping the provider to strip tools from requests (would leave a handler bound and hide the cause).

## R3 Refusal of a `song.notes` call
- Decision: rely on the strict tool loop: a call to a tool that was not offered fails with `tool.unknown`, no handler
  of that turn runs, nothing is resent (MG-174 contract).
- Alternatives: a stub handler returning an error (would put `song.notes` in the offered list, failing AC-1).

## R4 Privacy summary wording
- Decision: one statement id `content_scope`, sent=false, text: "Role tools share statistics only: note events
  (song.notes) and the full score are not offered to the model." Added only for statistics only, after `score_context`.
- Rationale: default summary text must stay byte-identical (AC-4 and MG-591 goldens).
