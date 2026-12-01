# MG-445 Timeline comparison: evidence

Worktree agent run on 2026-11-30, on top of MG-444 (da3850ee).

## Red phase

`red-phase-build.log`, `red-phase.log`: header and `core.timeline_compare` written first; with a stub the check failed
(`r.tracks.size() == 4`).

## Build and tests

- `build-release.log`: full Release build, /W4 /WX, exit 0.
- `ctest-release-targeted.log`: 106/106 passed (timeline suites including the existing `test_timeline_view` after the
  `viewportChanged` signal and the `setViewport` change, comparison, agent overlay, region locks, arrangement,
  workspace, envelope, `test_studio`, `ux.*`, `docs.*`, `research.*`, `governance.*`).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 10/10 targeted core tests passed.

`core.timeline_compare` (Qt-free): before/after with two sections swapped, 3 changed lead notes, 2 added and 1 removed
bass notes, a removed track, an added track, a changed chord, a key change, a tempo change and a metre change: per-track
counts, cells over the after version's sections (lead/d ~3, bass/a +2, bass/c -1 at old bar 6, perc/a -2, pad/a +1),
"moved bars 5-8 -> bars 9-12" and the reverse, chord +1 -1, key/tempo/metre flags and "Before:/After:" text; identical
versions; a longer version gives a trailing "bars 17-19" range; workspace: versions read by branch name and by version
id give the same comparison, an unknown ref is refused, and branch heads, history size and latest checkpoint are
unchanged. The first green run exposed that `Composition::totalBars` ignores notes when sections exist; the comparison
now uses the longer of sections and material.

`test_timeline_compare_panel` (offscreen, SQLite workspace): refs list main and the alternative; labels "Before: main @
w1-..." and "After: template/pop-3 @ w1-..."; naming scan clean; zoom on the before view, PageDown on the after view, the
after scroll bar and a zoom in overlay mode all leave both views on the same viewport; overlay hides the before view and
shows the strip; identical comparison; unknown ref refused; branch heads, version history, open song and revision token
unchanged; legacy mode compares the saved file with the open song without touching undo history.

## Other checks

`arch-check.log` clean; `research-check.log` (S623 new; S510 also informs); `ux-capability-check.log` 12 rows, 0 orphans.

## Spec Kit

- Analyze: 0 critical, 0 high (1 medium: fixture order with the metre change, handled).
- Converge: converged.
- Checklists left unchecked for the lead: requirements.md 0/16, timeline-comparison.md 0/16.

## Limitations

- The overlay strip summarises per track and section; note-level overlay inside the roll belongs to the piano roll.
- No merge or restore from the comparison. The panel is not docked. No user study.
