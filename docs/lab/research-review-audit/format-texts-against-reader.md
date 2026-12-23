# Do the format texts say what the reader does?

Group R60. Plan written 2026-12-23 at 02:19 EST, before the verdicts were set down. By reading only: no program was run and nothing was built. Exploratory.

## Method (fixed before the results)

- **Texts.** (a) `docs/mgl/chart.md`, whole. (b) The format sheet sent to the model with a song request, funk and industrial, in the version that the newest requests carry.
  Which version that is gets checked by comparing the text of the requests with the sheets in `resources/factory/guides/`.
- **Code.** `src/mgl/chart_reader.cpp`, `chart_text.cpp`, `chart_expand.cpp`, `chart_smf.cpp`, `chart_check.cpp`, `chart_diagnose.cpp`, with `chart_codes.cpp` for codes and
  `src/cli/main.cpp` for what the export prints. All at main 86b04d6225.
- **What is checked.** Each rule in (b), and each rule in (a) that says what a line does, is refused or is ignored.
- **Verdicts.** *Same*; *text wrong*; *text silent* about something that changes the music; *(a) and (b) disagree*.
- **For each difference.** Could an author who follows the text lose notes or get other music, and does the program say so? The list is ordered by that.
- **Not listed again as new.** The silent cases S1 to S9 of `mgchart-paper-code-statements.md` and the results of `sheet-marks-audit.md` and `songs-vs-request.md`.
- **Planted check.** P1 (true): "On a guitar lane, `x` in a G line plays at 86". P2 (false): "`BARS 2` also removes the bends and swells that stand after bar 2".
  Both go through the same reading.
