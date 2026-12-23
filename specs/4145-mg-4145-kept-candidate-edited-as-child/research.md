# Research: edit a kept candidate as a child

## R1 Scope and lock check
- Decision: rely on `edit::CandidateStore::edit` (candidate_record.cpp:100: the scoped proposal's scope and lock check,
  against the parent's scope and protected notes), reached through `CandidateFlow::keepEdit`.
- Rationale: one rule for every child; slot 6 owns it; no second check that could disagree.
- Coordination (T001, 2026-12-22 ~20:30 EST): slot 6 (a930828fd382f1d73) was told the calls (keepEdit, list, find, resultOf,
  damaged) and asked to reply only if a signature or the check changes; its earlier answer: keepEdit and list() unchanged.

## R2 The window's document
- Decision: a private `StudioDocument` without a workspace, loaded with a copy of the candidate's notes; the roll and its
  editor work on it as in the main window.
- Rationale: the existing roll editor needs a document; a copy can never write to the song.
- Alternatives: the aux roll window (AuxWindow) shows the song itself, not a candidate (rejected: it would edit the song).

## R3 Source and details of the child
- Decision: `CandidateSource::Tool`, tool `person.edit`, tool version 1, parameter `surface` (`studio` / `command line`),
  seed 0; note empty unless `--note`.
- Rationale: the source list has no person value and adding one changes slot 6's record vocabulary; the tool name records
  that the person made it.

## R4 Score file on the command line
- Decision: the JSON score as `export --format json` writes it (`compositionFromJson`); other files are refused with
  `ws.cli.usage`.
- Rationale: round trip with an existing command; MIDI import would drop ids that the scope check needs.

## R5 Write path
- Decision: reimport's pattern (`openExistingForWrite`, `guardedStore`, `guardRecheck`, `WorkspaceService::open(guard)`),
  then `CandidateFlow::open(svc, branch)` and `keepEdit`.
