# Contract: theme entry energy (MG-3844)

For a song composed by `composeSong(req)` with theme track T of minimum energy m:
1. `req.themeBelowEntryEnergy == false`: no recurrence note of T starts in a section with energy < m.
2. Compared with the same request and `themeBelowEntryEnergy == true`: every track other than T is identical; T's notes
   equal the earlier route's notes minus a set of notes, each starting in a section with energy < m; sections,
   chords, motifs, tempo and metadata are identical.
3. Package `request` JSON carries `"themeBelowEntryEnergy": true` only when on.
4. `reproduce(manifest, hash)` with no such key: new route first; if it differs, the earlier route; reason names the
   earlier route when that one matched.
5. `core.mg3844_theme_entry_energy` prints `mg3844_theme_entry_energy_check: OK` and one line per changed profile.
