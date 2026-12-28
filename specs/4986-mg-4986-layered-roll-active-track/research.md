# Research: MG-4986

## R1 Where "the roll in front" is answered
- Decision: in StudioShell, from `editViews_` (the tabs "Layered roll" and "Single-track roll", studio_shell.cpp:608-611).
- Rationale: the shell owns both tabs and the layered roll editor; MainWindow only knows the single-track roll.
- Alternatives: keyboard focus (rejected in Clarifications: menu and dock commands take focus away); syncing the two rolls'
  tracks (rejected: changes the single-track roll behind the person's back and is MG-4519's selection question).

## R2 A tab that is neither roll
- Decision: the roll tab shown last, the layered roll before any (Clarifications).
- Rationale: the person's last view of a track stays the one acted on.

## R3 No active track
- Decision: id 0 is passed through; each command's own no-track path runs (FR-004). No fallback to the other roll.

## R4 Test access
- Decision: drive the six through their QActions by object name (`actionRecordArm`, `actionPrivateParts`,
  `actionMergeFromBranch`, and the Regenerate selection and Mark hook actions) and `generateFromExtension(id)` for the
  extension; modal dialogs closed with a zero-time timer that reads their preset track first.
