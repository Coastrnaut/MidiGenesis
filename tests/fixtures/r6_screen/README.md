# MG-669 screen fixtures

Written for MG-669 (R6-008); original material, no copied music. `song.mgl` is a 12-note lead line, `transposed.mgl`
the same line up a perfect fourth (+5 semitones), `unrelated.mgl` an arpeggio in steady quarters with no 6-gram in
common. `refs.json` is the references manifest for `studio screen`; `golden_screen.json` the expected result
(input hashes replaced by placeholders).

Screen modes (MG-1241..MG-1245), also original material: `bg_scale_a.mgl` and `bg_scale_b.mgl` are background pieces
(scale runs in steady quarters) for the commonness-weighted overlap; `refs_background.json` adds them as the declared
background corpus; `refs_background_bad.json` declares a background piece with a refused provenance.

`long_ref.mgl`, `quote_song.mgl` and `refs_long.json` (MG-1243) are original material written for the absolute
shared-run rule: a 64-bar reference from a fixed pseudo-random sequence, and a song that holds its bars 9-10 three
semitones higher between low quarter notes, so the share of the reference is small but the shared run is two bars.

MG-1245 (diversity search screen): `refs_qd_unrelated.json` lists only the unrelated melody, so a search from
`song.mgl` flags nothing; `refs_qd_bad.json` lists `song.mgl` with the refused provenance `scraped`, so `studio lab qd
--references` stops with exit 5 before the search. `refs_qd_pop.json` approves the project-owned `../mgl/genres/pop.mgl`, so a search from that song flags its near copies.
