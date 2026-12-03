# Responsive layout of the Studio 2.0 shell (MG-402)

The Studio 2.0 shell (`--shell=studio2`) keeps every critical control visible, inside the window and unclipped in a
1280x720 logical window, at 100%, 150% and 200% display scale, in every workspace at both levels.

## What changed

- **Header.** The global transport has its own row under the workspace tabs. Secondary header text (song title,
  branch, revision, drafts, providers, tempo, key, meter, transport state) elides with "..." when the window is narrow;
  the whole text stays in the spoken name and the tooltip. The playhead position and the save state never elide.
- **Shell panels** (track manager, section inspector, harmony, motif and energy lanes, context inspector,
  notifications, AI providers, AI composer) sit in frameless scroll areas like the classic panels (MG-534), so a
  wide panel scrolls inside its dock instead of widening the window.
- **Edit page splitter** (`editSplitter`): the arrangement strip, the roll with its keyboard (`rollRow`) and the
  velocity and controller lanes share one vertical splitter. The roll never collapses; the others can be dragged
  shut. Sizes are kept per level (setting `shell/editSplitter/<level>`), a damaged saved state is ignored, and View >
  Reset layout restores the default.
- **Panel areas** (View > Panel areas): Fold left panels (Ctrl+F7), Fold right panels (Ctrl+F8), Fold bottom panels
  (Ctrl+F9) and Focus on editor (Ctrl+F11). The same command again brings back exactly the panels that were open, with
  the same ones in front. Opening a panel of a folded area from View > Panels unfolds that area. Folds are kept per
  workspace and level (setting `shell/fold/<workspace>/<level>`), next to the saved dock layout. Floating panels are
  not folded.
- **Automatic folding.** When the workspace page would fall below 960x420 logical pixels (800x360 until MG-403 applied the token theme at start, which put the shell's own minimum width above 800), the shell folds the bottom
  area while the height is short, then the right and the left area while the width is short, and says so in the status
  bar. Automatic folds come back by themselves when the window has room again; the musician's folds never do. An area
  the musician brings back after an automatic fold stays until the window has room for every area.
- None of this changes the song, its revision, the transport or a panel's content; all settings are per-user view
  preferences and never part of a song, a workspace database or an export.

## Evidence

CTest `core.shell_responsive` (Qt-free) checks the fold text round trip (fixed example and 200 random states), refusal
of damaged text, the automatic planner against a brute-force reference on 1,000 random windows, the critical-control
table and the fold keys. CTest `test_responsive_layout`, `test_responsive_layout_150` and `test_responsive_layout_200`
run the studio2 window on the offscreen platform at toolkit scale 1, 1.5 and 2.

Result (2026-12-01): at each of the three scales, 10 workspace/level combinations at 1280x720 logical, 130 critical
controls judged, 0 inaccessible; window minimum within 1280x720; fold and unfold of each area restored the same panels
in every workspace; the song revision and the transport state did not change. Logs: `.autonomy/evidence/MG-402/`.

### Screenshots from the real host

Window renders (`QWidget::grab`) made on the build host's Windows platform (not the offscreen platform), not
photographs of a monitor. The host screen is 1728x1084 logical at 100%. At toolkit scale 150% and 200% that screen is
only 1152x723 and 864x542 logical, so the window manager kept the window smaller than the requested 1280x720; the file
names give the actual logical size. In all nine renders the critical-control check of the live window found 0
inaccessible controls (at 200% the window's minimum height, 588, is taller than the screen's available 518).

| Scale | Compose (Simple) | Edit (Professional) | Arrange (Professional) |
|---|---|---|---|
| 100% | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-1280x720-scale100-windows.png) | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-1280x720-scale100-windows.png) | [1280x720](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-1280x720-scale100-windows.png) |
| 150% | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-1155x710-scale150-windows.png) | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-1155x710-scale150-windows.png) | [1155x710](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-1155x710-scale150-windows.png) |
| 200% | [866x555](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-compose-simple-866x555-scale200-windows.png) | [866x588](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-edit-professional-866x588-scale200-windows.png) | [866x588](../../../../../../.autonomy/evidence/MG-402/screenshots/mg-402-arrange-professional-866x588-scale200-windows.png) |

The renders also show that on this host (Windows in dark mode) the menu bar and header take the system's dark colours
while the canvases keep the light theme; theme consistency is MG-403.

## Limitations

- Display scale is the toolkit scale factor; the real Windows display setting, moving the window between monitors of
  different scale and changing the scale while running are owner-pending.
- A 1280x720 window at 150% or 200% needs a screen of at least 1920x1080 or 2560x1440 pixels; the build host's screen
  is smaller, so the real-host renders at those scales are smaller windows (see above).
- The dividers of the Edit splitter are pointer controls; keyboard users get more editor room with the fold commands
  and the Simple level.
