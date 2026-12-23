# Contract: title and metre of a merge (MG-4120)

Extends MG-3563 (merge-song-parts.md) without editing it. Applies to every merge and promotion.

1. `title` is taken (listed in `taken`) when only the other version changed it and the merge covers the whole song.
2. `title` is left out with `both_changed` when both versions changed it differently, with `outside_scope` for a merge of
   chosen tracks or bars; the current title stays.
3. A version whose title equals the current one, or whose title the other version did not change, adds nothing.
4. `metre` is taken when the current song has no note, only the other version changed the metre and the merge covers the
   whole song; for an empty song and a part-merge it is left out with `outside_scope`; for a song with notes the MG-3563
   rule holds (`metre_not_merged`, `both_changed`).
5. The MIDI export writes the stored title (unchanged rule); so after an accept the file carries the accepted title.
