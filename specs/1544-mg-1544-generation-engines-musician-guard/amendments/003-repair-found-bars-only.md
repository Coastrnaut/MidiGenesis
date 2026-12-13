# Amendment 003: repair only the found bars (lead 2026-12-12 21:36 EST)

Three small follow-ups, all with the guard on only (it stays off by default, so no existing output changes):

1. **Only the bars of the findings are repaired.** `PadBassFinding` gains `endBar` (the bar after the run's last
   sounding bar, or the window's end). `guardPadBassLine` splits and re-pitches only notes starting in
   `[bar, endBar)` of some finding; every other note is returned exactly, so a good held chord is not struck again every
   2 bars.
2. **The repair's 8-bar step counts held notes like the check.** With `wholeChord` a note held into a window adds its
   pitch, as in `padBassFindings`; the step runs only on windows that were found.
3. **Test name.** The Qt slot `TestMcpGenerators::padBassGuardByDefault` is now `padBassGuardOptIn` (the guard is off
   by default since 21:23; the old name said the opposite).

Tests (written and compiled, not run): `pad_bass_guard_check` check 11 (a 3-bar held note before an 8-bar stuck
stretch comes back exactly; no finding after the repair).
