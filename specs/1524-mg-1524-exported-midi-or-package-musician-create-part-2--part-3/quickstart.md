# Quickstart: MG-1524

1. `midigenesis export song.mgproj --dir out --name s --text-notation --no-audio` → `out/s/score.abc`, `out/s/score.ly`, line `text_notation: ...`.
2. `ctest --preset agent-ninja-release -R backlog.cap_0173.ac03_export_lilypond_and_abc` → pass; output says whether LilyPond engraved.
3. With LilyPond installed: `lilypond -o out/s/score out/s/score.ly` → exit 0.
