# Contract: song-level theme stream (MG-1474)

## Core
`mgl::CompileOptions::songTheme` (default false). When true, a lead-role ENGINE cell's engine run uses
`root.substream(K)` with K = `mgl/<track name>/song_theme` (CellSeedKeys::Name) or `mgl/t<track index>/song_theme`
(CellSeedKeys::Position). Every other stream, cell and track is unchanged. `CompileResult::phraseStructure` lists one
entry per lead track with ENGINE cells, per unmuted ENGINE section of it.

## CLI
`midigenesis mgl compile PLAN --out FILE.mid --song-theme` prints, after the diagnostics, on stderr:
`phrase structure: <track> <section>: <label> <label> ...` (one line per entry; an entry without phrases prints no labels).

## Metadata and replay
`mgl.theme_stream = song` when on. `mgl::replayPlan(..., songTheme)` and `midigenesis_ws studio reproduce` read it and
replay with the option.
