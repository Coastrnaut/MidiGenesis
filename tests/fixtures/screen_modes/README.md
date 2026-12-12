# Screen-mode fixtures (MG-1241..MG-1245)

Original material written for the screen-mode cases of `tests/cli/studio/screen/screen_modes.cmake`; no copied music.

- `song.mgl`, `transposed.mgl`, `unrelated.mgl` and `refs.json`: the same notes and sources as the MG-669 screen
  fixtures, kept here so every screen-mode case reads one folder.
- MG-1242: `bg_scale_a.mgl` and `bg_scale_b.mgl` are background pieces (scale runs in steady quarters);
  `refs_background.json` declares them as the background corpus; `refs_background_bad.json` declares a background
  piece with a refused provenance.
- MG-1243/MG-1244: `long_ref.mgl` is a 64-bar line (fixed pseudo-random generator, seed 12345); `quote_song.mgl` quotes
  its bars 9-10 up three semitones at bars 3-4 between low quarters; `refs_long.json` lists the long line.
- MG-1245: `refs_qd_pop.json` approves the project-owned `../mgl/genres/pop.mgl`, so a search from that song flags its
  near copies; `refs_qd_unrelated.json` lists only the unrelated line, so it flags nothing; `refs_qd_bad.json` lists
  `song.mgl` with the refused provenance `scraped`, so the search stops with exit 5.
