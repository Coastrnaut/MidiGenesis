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
- Decision: `mgl::parseAny` (text or JSON plan, as the editor accepts both) then, when it parses, `mgl::compile(doc)` with default options; errors only; first by
  (line, column).
- Rationale: matches what the editor's compile does before accept; the result is discarded.

## R4 Notice or status bar
- Decision: one notice of the notice area.
- Rationale: MG-1315 (the synced-folder warning) uses it for the same kind of sentence. The status bar of the first
  implementation shared its row with eight other labels; a sentence of 200 characters does not fit there, and every later
  status message hides a passing one.
- Alternative: the permanent status label of the branch of 24 December (dropped).
