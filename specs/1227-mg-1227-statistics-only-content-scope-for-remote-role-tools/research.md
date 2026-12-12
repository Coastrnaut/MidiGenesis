# Research: MG-1227

## R1 Which tools carry note events
- Decision: `song.notes`, `song.plan` and `song.motifs`; `song.propose` is withheld too because it needs the full score.
- Rationale: src/orchestration/song_tools.cpp: `song.notes` returns note events, the plan text holds patched notes and
  theme pitches, and motifs hold degrees and durations. Registry entries in role sets are generation/analysis tools
  that take parameters, not the song's notes.
- Alternatives: a tool-spec flag per song tool (more churn for one tool; can be added later behind the same function).

## R1b Answers that depend on the notes
- Decision: the draft check and the propose tool compute their answers from a copy of the song without its notes.
- Rationale: an answer that cannot see the notes cannot tell them, whatever the model asks. Filtering the real answer
  field by field would still leave "accepted or not", which alone gives exact pitches when a melody is transposed step
  by step (src/mgl/transaction.cpp refuses the step that leaves MIDI 0..127).
- Alternatives: withholding the draft check (a role could then not check the shape of a patch at all).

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
  (song.notes), the plan text (song.plan), motifs (song.motifs) and the full score are not offered to the model." Added only for statistics only, after `score_context`.
- Rationale: default summary text must stay byte-identical (AC-4 and MG-591 goldens).
