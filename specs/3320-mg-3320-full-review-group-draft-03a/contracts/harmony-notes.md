# Contract: theory harmony-notes (mg.studio.harmony_notes/1)

`studio theory harmony-notes [--project DIR] [--branch NAME] [--json]` reads the branch head; side effect read; exit codes
0, 1, 2, 3, 4, 5, 7. A song over 1024 bars exits 7: the core code `theory.harmony_notes.too_long` is reported as `studio.refused.harmony_notes_too_long`.

Core (Qt-free): `mg::analysis::HarmonyMap mg::analysis::harmonyFromNotes(const Composition&)`; returns
`Result<HarmonyMap>` (fails only for too_long).

JSON result (keys as the core writer orders them, by name):

```text
{schema: "mg.studio.harmony_notes/1",
 bars: [{bar, start, heard: null | {symbol, root, pitch_classes}, sounding: [pc...], declared: null | {symbol, root, pitch_classes}, agreement}],
 non_chord_tones: [{track, track_index, bar, beat, offset, pitch, start}],   // none from a bar with no heard chord
 counts: {bars, heard, agree, differ, unknown, non_chord_tones}}
```

Text output: one line per bar `bar N: heard <sym|none> declared <sym|none> <agreement>`, then one line per non-chord tone
`non-chord tone: <track> bar N beat B +T pitch P`.
