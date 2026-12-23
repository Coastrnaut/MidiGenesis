# Research: MG-1638

## R1 What is the draft
- Decision: the checkpoint's DraftBundle key `mgl.source` (MG-328 editor draft).
- Rationale: it is the only stored song text that is not an accepted version; the studio restores it into the editor
  (`mainwindow.cpp:204`) while the song is the head. Draft branches (`BranchKind::Draft`) are accepted versions on
  another branch and already open as themselves.
- Alternatives: draft branches of interrupted runs (`ws_cli.cpp:352`, "unfinished draft"): these are versions, not
  broken text, and are listed by the open command already.

## R2 Unreadable vs no draft
- Decision: read `latestCheckpoint` directly and call `DraftBundle::parse`; a parse failure is `unreadable`.
- Rationale: `latestDrafts` returns an empty bundle when the blob is not a bundle (`plan_bridge.h:78`), which would hide
  the damage as "no draft".

## R3 Compile check
- Decision: `mgl::parseText` then, when it parses, `mgl::compile(doc)` with default options; errors only; first by
  (line, column).
- Rationale: matches what the editor's compile does before accept; the result is discarded.
