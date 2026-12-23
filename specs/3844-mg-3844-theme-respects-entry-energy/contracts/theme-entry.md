# Contract: theme entry energy (MG-3844)

For a song composed by `composeSong(req)` with theme track T of minimum energy m:
1. `req.themeBelowEntryEnergy == false`: no recurrence note of T starts in a section with energy < m.
2. Compared with the same request and `themeBelowEntryEnergy == true`: every track other than T is identical; T's notes
   equal the earlier route's notes minus a set of notes, each starting in a section with energy < m; sections,
   chords, motifs, tempo and metadata are identical.
3. Stored `request` JSON (`requestToJson`) carries `"themeEntryEnergy": true` when `themeBelowEntryEnergy` is false and
   never the key `themeBelowEntryEnergy`; `requestFromJson` reads a missing key as `themeBelowEntryEnergy = true`.
4. `reproduce(manifest, hash)` rebuilds by the route its stored request names, with no fallback: a manifest written
   before MG-3844 (no key) rebuilds the old notes.
5. `core.mg3844_theme_entry_energy` prints `mg3844_theme_entry_energy_check: OK` and one line per changed profile.
