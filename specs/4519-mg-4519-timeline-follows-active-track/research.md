# Research: Timeline and inspector follow the active track

## R1. Who hears a roll's move
- Decision: today only the layered editor (pianoroll_edit.cpp:35) and, for the classic roll, the Tracks panel row (mainwindow.cpp:688-692) hear it; nothing writes the shared selection (research JPEND MMM.md MG-4519, confirmed at 4fd72c77b9).

## R2. Which signal to follow
- Decision: the view's `activeTrackChanged` (keyboard only), not the editor's `activeTrackShown`.
- Rationale: `activeTrackShown` also fires for the song-open default (studio_shell.cpp:592) and for timeline activations (:631, :634); following it selects the first track on open and cuts a selection of several tracks (research's naive build).
- Alternatives considered: a guard flag while the shell sets the roll's track; rejected as harder to read than following the person's own moves only.

## R3. The rule
- Decision: no track → nothing; a selected track → `setActiveTrack`; another → `selectTrack` (only it).
- Rationale: SharedSelection already refuses `setActiveTrack` for an unselected track and keeps the list for a selected one; both are silent when nothing changes.

## R4. The other moves
- Decision: Alt+Left/Right (studio_shell.cpp:2508) and opening a finding (:2542) call the same function after the roll's change; the Tracks panel (:597) and timelines (:631, :634) keep their own selection handling.

## R5. Second editor window
- Decision: unchanged; it has its own roll and active track (aux_window.cpp:50-54) and is not connected.
