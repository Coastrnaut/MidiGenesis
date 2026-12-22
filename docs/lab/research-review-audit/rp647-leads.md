# RP-647, second part: the thirty title-only leads, read

Read on 2026-12-22 (EST). One row per paper is in `rp647-leads.tsv`: what was read, what it found, its limits, and what it
means for our claim. The papers, the claim nodes and the evidence counts are unchanged; nothing here is counted yet.

## Result

- **30 leads: 21 read in the full text or its main parts, 5 by abstract only, 4 not readable (see below).**
- **No claim falls, and none needs a new wording.** Six sentences would be better with an addition.
- The most useful finding narrows a caution in our papers: that resampling is a competitive rival to located feedback. For
  small models with many constraints at once it was clearly worse (L17). With the best available check the two were about equal (L16).
  This is text, not music, so our own comparison stays untested.
- The name of a model and temperature 0 do not fix its answers; the serving program matters too (L01). Our local Qwen runs
  should record the program and its version. Whether they already do was not checked here.
- Validation is not correctness, also outside music: 13 of 22 failures in a design like ours had passed the check (L03).
- L28 is not new evidence. It is the pilot of the 2023 study that the C19 node already counts.

## Proposed text (not applied)

Old text was checked by script on this branch: each appears exactly once in its file. New sources need an entry in
`bibliography.bib`; the letter in "2025b" depends on the final list.

**1. `technical-report.md`, Section 6.9 (C06); source L17, L16**

- Old: Even then, gains depend on the model, and resampling is a competitive baseline in code and math studies.
- New: Even then, gains depend on the model, and resampling is a competitive baseline in code and math studies. In text tasks with stacked constraints it matched revision when both used the best available check (Ferraz et al. 2024), but for two small models at six constraints it fell behind repair with located tool feedback and past examples (36.3% against 49.2%, and 6.8% against 23.6%; Zhang et al. 2025b).

**2. `manuscript.md`, Section 7.3 (C06); source L17**

- Old: The gain from a repair loop may come from verification plus resampling rather than from located feedback (Stechly et al. 2025).
- New: The gain from a repair loop may come from verification plus resampling rather than from located feedback (Stechly et al. 2025), although for small models with many text constraints located tool feedback did better than resampling (Zhang et al. 2025b).

**3. `technical-report.md`, Section 6.1 (C20, C11); source L01**

- Old: Whether the local Qwen path repeats under fixed hardware, software and settings is untested here.
- New: Whether the local Qwen path repeats under fixed hardware, software and settings is untested here. The program that serves the model has to be recorded as well: in one preprint the same weights at temperature 0 on the same GPU scored up to 16.6 points apart under different serving programs, in part because of hidden default settings (Pape et al. 2026; LM Studio was not tested).

**4. `technical-report.md`, Section 1.1, "Outside music" (C01); source L03**

- Old: PAL has the model write a program that an interpreter runs (Gao et al. 2023b).
- New: PAL has the model write a program that an interpreter runs (Gao et al. 2023b). In PlanCompiler, a model writes a typed plan that is checked and compiled into code; 278 of 300 data tasks succeeded, against 202 and 187 when two other models wrote the code directly, but 13 of the 22 failures had passed validation (Harikumar 2026, single-author preprint, tasks built around its own parts list).

**5. `technical-report.md`, Section 2.7 (C13, C15); source L22**

- Old: So we treat all metrics as diagnostics, not as quality measures.
- New: So we treat all metrics as diagnostics, not as quality measures. For example, a common polyphony metric based on sounding notes did not follow 25 musicians' rankings of 15 four-part excerpts, while a measure of how independent the parts are did (Row and Fazekas 2026).

**6. `technical-report.md`, Section 9.3 (C19); source L28 and its 2023 follow-up, read as abstract; the fitted cutoff is from our C19 node**

- Old: studies with no copying ground truth or with cutoffs fitted on the authors' own cases).
- New: studies with no copying ground truth or with cutoffs fitted on the authors' own cases). Against 40 court decisions the best automatic measure reached 75%, at a cutoff fitted on the same cases, below the 83% of listeners who heard the full audio (Yuan et al. 2023).

Optional: Section 3.1 of the technical report could add, after Tam et al., that scores also change with the choice of format
and differently per model (L15). In the C13 node, the phrase "no symbolic per-piece validation found" could become "only one
small per-excerpt check of one construct found (L22)".

## What could not be read

- **Abstract only:** L19, L24 (the Lempel-Ziv paper), L25, L27, L29. These should not be counted as evidence.
- **Title and record only:** L04, L09. **Title only, no record found:** L21, L23. These four stay open.
- Read in part, as the table says: L07, L10, L11, L12, L13, L15, L17, L18, L20, L26, L30.
- Numbers were taken from the papers as printed. No data or code of any paper was re-run.

## Applied, with one correction (research lead, 2026-12-22)

Proposals 1 to 5 are in the papers. **Proposal 1 was wrong about L16.** Appendix B.2 of the source says resampling did better than
revision when the feedback was strong ("Generate-and-Rank outperforms DeCRIM") and poorly when it was weak. The text above and row L16 say the
two were about equal; read this correction instead. Proposal 6 is not applied, because its source was read only as an abstract.
The figures of L01, L03 and L17 and the 0.97 of L22 were checked in the saved texts.
