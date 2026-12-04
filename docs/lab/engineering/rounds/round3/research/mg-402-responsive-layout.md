# Research notes: MG-402 Responsive layout

Sources: S760, S761 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S760 Qt 6 QSplitter (Detailed Description; childrenCollapsible; setCollapsible; Security Considerations) | Children resize between minimum hint and maximum; collapsible children can reach zero; per-child collapsibility; versioned saveState, restoreState reports failure and checks only format and version | One vertical splitter for strip, roll and lanes, with a non-collapsible roll, gives the roll room on a 720 px window; saved sizes are a per-user view preference and a failed restore keeps the default | Fixed heights; a dock per lane | `test_responsive_layout` (editSplitter) |
| S761 Microsoft, Screen sizes and breakpoints (Breakpoints; Effective pixels and scale factor) | Design for a few window-size classes in effective pixels; the system scales by plateaus (100%, 150%, 200% ...) | Guaranteeing the critical controls at 1280x720 logical covers 1280x720 at 100%, 1920x1080 at 150% and 2560x1440 at 200% | Hard minimum window size; per-scale layouts | `test_responsive_layout` (criticalControlsAt1280x720 at three scales) |

Design notes (project decisions):

- Fold, never remove: a folded area hides its panels and remembers which were open and in front; unfolding restores
  exactly that set (autocreator.md section 4: no feature removed by hiding docks).
- Automatic folding only when the workspace page would drop below 960x420 logical pixels (800x360 until MG-403; the shell's own minimum width is about 800) (a comfortable editing
  area; the widgets' hard minimums already stop the window shrinking further): the bottom area while the height is
  short (lanes and analysis are the most optional while editing), then right, then left while the width is short
  (track list last, it is the main navigation). Folds made by the musician are never undone automatically, and an
  area the musician brings back is not folded again until every area fits.
- Keys Ctrl+F7/F8/F9 and Ctrl+F11: Ctrl+Alt+arrows are taken by the layered roll (edge resizing) and act as AltGr on
  many keyboard layouts.

## Limits

- Display scaling is exercised with the toolkit scale factor on the offscreen platform (as MG-534); real monitors,
  moving the window between monitors and changing the scale while running are owner-pending.
- The screenshots are window renders made on the build host's Windows platform, not photographs of a monitor.
