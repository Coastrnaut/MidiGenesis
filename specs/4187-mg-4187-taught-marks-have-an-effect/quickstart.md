# Quickstart: seeing the MG-4187 remarks

Prerequisites: a Release build (`build/windows-msvc-ninja/Release`), or a read-only shared drop.

1. Write a small funk chart with a CONGA pattern used in a section and, below it in the same section, a KIT pattern with `over`
   over the same bars.
2. Run `midigenesis_ws studio chart check FILE.mgchart --dialect funk --json`. Expected: `accepted` true and one finding
   `chart.note.over_kit` naming the KIT line, the CONGA pattern, the lane and the count of removed notes.
3. Move the CONGA use below the KIT use and check again. Expected: no `chart.note.over_kit`.
4. For each note in contracts/check-findings.md, write the chart with the mark and without it; check both (only the first has
   the note) and export both with `midigenesis midi-export FILE --dialect funk --out X.mid` (the two files are the same bytes).
5. Run the tests: `ctest --preset agent-ninja-release -R "^(core\.chart_lossless$|core\.chart_marks_|cli\.chart_marks_|core\.chart_|cli\.chart_)"`.
   Expected: all pass, and each planted case in `core.chart_marks_planted` is caught.
