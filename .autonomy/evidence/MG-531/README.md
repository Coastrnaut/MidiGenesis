# MG-531 Accessible arrangement - evidence

Worktree agent run, 2026-12-01. Implementation commit eac32447 (before the main merge 34fe5d0a), verified after the
merge on the branch with MG-526..534 in the working tree. Release build plus the Qt-free core preset; no Debug build.
The concurrent MG-530 piano-roll work owns `src/pianoroll` and `src/gui/pianoroll*`; none of those files was edited.

Baseline: the arrangement timeline's marker click (section focus plus its range over all tracks), Ctrl+click on a lane
header, and a click on a bar of a lane had no keyboard equivalent; Shift+Left/Right extended a range only after a
pointer click had set the anchor. The timeline spoke the lane and section but no AI work.

Files:
- `red-phase-build.log`: `core.accessible_arrangement` built before `src/arrange/accessible_arrangement.cpp` existed: 4 unresolved externals (LNK2019).
- `build-release.log`, `core-build-debug.log`: builds, 0 warnings.
- `test_accessible_arrangement.txt`: 10/10 (8 test slots). Each pointer gesture was performed on one view of a song, and its keys on a second view with its own selection. The end states were equal for these pairs:
  - marker click = Right Right Enter (also Space)
  - lane header click = Down Down
  - Ctrl+click = Ctrl+Down and Ctrl+Up
  - bar click = Ctrl+Right x3
  - Shift+click = Shift+Right x3

  The other slots cover the rest:
  - The overview click and the End key both leave the target visible with follow suspended.
  - Wheel = PageDown.
  - Ctrl+wheel and `+` both make the same zoom step.
  - Shift+arrows work without a pointer anchor and stop at the first and last bar.
  - Songs without sections or tracks are safe, and so is a song whose timeline cannot be built (convergence task T013): every new key is a no-op and the status says the timeline is unavailable.
  - With a stored agent candidate in an on-disk workspace, the spoken status names "Bass (track 2 of 3)", "Verse bars 5-8" and the candidate branch, says "no AI work recorded here" for an empty cell, and without an overlay says AI work is shown only for a song workspace.
  - Ctrl+L gives the whole listing.
  - Overlay panel cells speak the track, section and work, and keyboard cell selection shows the same detail as a click.
  - keyboard.md equals the parity table.
  - Tab leaves the view.
- `ctest-release-targeted.log`: 59/59. Includes `core.accessible_arrangement`, `test_timeline_view`, `test_agent_overlay_panel`, keymap, focus traversal and naming.
- `ctest-core-debug.log`: 303/303. Includes `core.accessible_arrangement`.
- `ctest-governance-docs-ux.log`: 74/74. Includes `ux.inventory_drift` (the inventory is unchanged) and the capability map.

Sources: S690 (Understanding SC 2.1.1 Keyboard), S691 (WAI-ARIA APG grid pattern); S336 (WCAG2ICT) also informs.

Limitations:
- Automated parity in Qt on the offscreen platform.
- No Narrator or Accessibility Insights walkthrough (MG-540, owner-pending).
- English wording only.
