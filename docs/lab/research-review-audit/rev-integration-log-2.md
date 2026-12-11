# Integration log 2: REV-12 proposals and one 10.3 wording merge

Date: 2026-12-09. Editor: research/paper worktree, `docs/lab/paper/manuscript.md` only.
Sources: [rev12-manuscript-proposals.md](rev12-manuscript-proposals.md) (R12-M1..M6) and the flag W2 in
[rev-integration-log-1.md](rev-integration-log-1.md). Each edit matched its quoted old text exactly once; where the
quoted anchor spanned a line wrap in the manuscript, it matched with the wrap in place of a space.

## Applied

| Item | Section | Change |
|---|---|---|
| R12-M1 | 3.7, last sentence | Added after "...chord labels and a regular metre.": metrics read notated values, not sound (except the preview-render audio descriptors); no metric declared instrument-invariant; lead-track metrics read track roles, which imported MIDI infers from program numbers. Verbatim. |
| R12-M2 | 5.6 | Added the accent-alignment formula sentence (on-beat minus off-beat mean velocity over 64; ×0.82 exceeds 0.05 when the gap exceeds about 18 steps; count over the 24 pieces not recorded) after "...where it had passed in the earlier study." Parenthesis replaced with "(the velocity failure is expected from the formula for such pieces, and a serialisation effect may add to it)". Verbatim. |
| R12-M3 | 5.7 | Named the five X7 objectives and their unit in the first sentence. Verbatim. |
| R12-M4 | 8.1, construct validity | Added after "X2 and X8 scored declared metadata, not attributes realised in the notes.": the plan-reading metrics (chord-tone ratio, cadence strength, final resolution, energy fit). Verbatim. |
| R12-M5 | 8.2, limitation 16 | Added after "...lose or change their input after export and re-import.": energy fit returns 0.5 after re-import and the composite counts it; chord-map metrics return unknown and the composite averages fewer metrics. Verbatim. |
| R12-M6 | 10.3, F2 (CS-1 with CS-2) description | Added after "...needed to reach an acceptable export (E).": unit of E (insertions plus deletions, a change counts two; fixed repair price) and the exact-tuple comparison of P and E (velocity counts; tempo, controller, chord symbols not seen). Verbatim. |
| W2 merge | 10.3 | The two sentences "That agent is of the same model family ... the direction of any effect is unknown." and "The same session wrote this report ... the direction of that bias is unknown." merged into one: "That agent is of the same model family as the model under test, so briefs and answers may share wording habits, and it wrote this report, knows the planned Round 8 changes and will write the briefs knowing both; the direction of either effect is unknown." Facts kept: same model family, shared wording habits, wrote the report, knows the Round 8 changes, will write the briefs knowing both, direction unknown. |

## Not applied

- **R12-M7** (reporting rules for the RC1 post-run slots): not applied, by instruction. For the REV-11 fill sheets.
- **R12-M2 "Also" note** (section 7.3 and section 8.1 to take the same wording): not applied. Section 7.3 holds the
  quoted phrase ("so the velocity failure could partly be a serialisation effect", Metrics (C13) paragraph), but the
  proposal gives no replacement text for that context (its "for such pieces" refers back to the 5.6 formula sentence);
  section 8.1 has no quoted anchor. Left for a wording pass with proposed text.
- R12-M6 mentions "the candidate table": the table in 10.3 has no "(E)" text, so only the F2 paragraph took it.

## Constraint check (after editing)

| Check | Result |
|---|---|
| CRLF kept | 1500 lines, 1500 CRLF, 0 bare LF |
| "## 5. Results" | exactly 1 |
| `r6:` / `<!--` / `[@` | 0 / 0 / 0 |
| doi: / arXiv: | 73 / 85 (unchanged from HEAD) |
| Table and Figure order | Table 1, Figure 1, Tables 2-3, Figure 2, Tables 4-11: in order |
