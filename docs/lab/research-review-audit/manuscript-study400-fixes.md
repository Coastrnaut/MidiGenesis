# Manuscript fixes: 400 USD study consistency (findings 1-15) and REV-16 re-check residuals (R1, R2, I1, I2)

Research, 2026-12-09 (EST). Applies the 15 findings of
[manuscript-study400-consistency.md](manuscript-study400-consistency.md) (written against the manuscript at 1bda1bbfc)
and residuals R1, R2 and info items I1, I2 of [rev16-factcheck-recheck.md](rev16-factcheck-recheck.md) to
`docs/lab/paper/manuscript.md`. Each fix was located by its old text, not by line number; every old text was found
exactly once. Line numbers below are those of the edited file.

- Before: sha256 `3cb7c6367cdb1ced7afeb6bc58eb9a153202557d59350ccee9ed74b56e10c4d6` (HEAD, no uncommitted change)
- After: sha256 `44b94fe2a45d0e5a91a5b3b49b180869da13726c79873b75dc780cd3ff37dd94`

Method: Python, file opened with `newline=''`; old texts matched with any whitespace (space or CRLF) between words;
each edited prose paragraph re-wrapped at 120 columns, with no wrapped line allowed to start with a list, heading,
quote or table marker. Table rows stay one line each. Only the manuscript and this log were edited. No "Track A" or
"Track B" wording exists in the manuscript, and none was touched. No run output was read; out/ was not opened.

Process note: the first pass re-wrapped Section 10.2 as one paragraph, because its list items have no blank line
between them. That was caught in the word diff and repaired in the same session from the pre-edit copy: items 2-5
are restored byte for byte, and only item 1 carries the F7 change. The "after" hash is of the repaired file.

## 1. Design sources re-checked (all at HEAD 7ea7e185a)

- `rev14-new-study-protocol-draft.md`, rev 2026-12-09d (d565f3770): sections 1, 11-14 and the owner answers.
- `study400-funding-triggers.md` (sealed aa9786350): sections 1, 2, T1-T6, 5, 6, 7; amendments 001-004.
- `option3-400-proposal.md`: "Pilot within the 20 USD cap", "T1 grid (rev 2026-12-09c)".
- `paper/candidate-studies.md` at 7ea7e185a (48 dated superseded notes): section 5, the status rows, "O14 decided",
  "O01 decided".
- `h2-h3-power-check.md` (f82e74039): independent re-simulation; verdict "agree" on all 40 cited cells.

Figures that changed since the consistency check: the planning view is now n = 100 with D (was n = 110 with D), 508
planned cells and 282.80 USD (was 548 and 304.80), committed 362.80 (was 384.80). None of these figures is in any
replacement text: the consistency note cites 548 cells only in its reasoning for finding 1, and the replacement text
quotes only the 28 USD pilot cap. The pilot (option (f), 48 cells, 26.80 USD planned, cap 28) is unchanged. The power
figures (H2 0.26 / 0.38, H3 0.19 / 0.29 at n = 100 / 150, F1 0.35 at n = 100) are unchanged in REV-14 section 12 and
reproduced by h2-h3-power-check.md. So no figure needed adjustment. One wording was adjusted (F8, below).

## 2. Changes

| Id | Where now | Old | New | Re-checked against | Result |
|---|---|---|---|---|---|
| F1 | Status block, ms:8-14 | "The registered primary question is not answered here; it passes unchanged to a later study of about 400 run slots on a 400 USD cap (the "400 USD study"), which cites this report only as design rationale, never as evidence." | "The registered primary question is not answered here, and the later study planned under a 400 USD hard cap (the "400 USD study") does not take it up either: it asks narrower questions about scoped regeneration under locks and about declared context (Section 10.3). That study is staged: a paid pilot of up to 28 USD, then outcome-blind funding triggers decide whether its paid family runs. It cites this report only as design rationale, never as evidence." | REV-14 d preamble and section 13 (pilot cap 28 USD; no budget committed); triggers section 1; amendment 001; REV-14 d line 748 "No second paid study is in this plan"; register section 5 | applied as written |
| F2 | Abstract, ms:24-25 | "The question passes unchanged to a later 400 USD study." | "The question stays open; the later 400 USD study asks narrower questions about scoped regeneration and declared context (Section 10.3)." | as F1 | applied as written |
| F3 | Section 1, ms:74-75 | "The question passes, with its wording unchanged, to the later 400 USD study." | "The question stays open, with its wording unchanged. The later 400 USD study does not test it; it asks narrower questions about scoped regeneration under locks and about declared context (Section 10.3)." | as F1 | applied as written |
| F4 | Section 7.1 Scope, ms:890-891 | "The registered primary question stays unanswered here and passes unchanged to the later 400 USD study, which cites this report only as design rationale." | "The registered primary question stays unanswered here. The later 400 USD study does not test it (Section 10.3); that study cites this report only as design rationale." | as F1 | applied as written |
| F5 | Section 7.1 Scope, ms:885-886 | "When those arms run, replay lets the engine stage ..." | "If those arms are run in later work, replay lets the engine stage ..." (rest unchanged) | option3 "not worth it ... a second paid study"; register section 5 row "A second paid study beside option 3"; REV-14 d line 748 | applied as written |
| F6 | Section 10 heading, ms:1121-1124 | "## 10. What the 400 USD study should test" | "## 10. Open tests and the planned 400 USD study", then the new first paragraph "Sections 10.1 and 10.2 list tests this report could not run. The planned 400 USD study does not include them (Section 10.3); they stay open for later work under a separate approval." | as F5 | applied as written |
| F7 | Section 10.2 item 1, ms:1138-1140 | "1. Run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under an approved cap, ..." | "1. Outside the 400 USD study, which does not include them: run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under a separately approved cap, ..." (rest unchanged) | as F5 | applied as written (items 2-5 unchanged; see process note) |
| F8 | Section 10.3 opening, ms:1151-1164 | "It lists the questions the 400 USD study may choose from, as kept in the candidate register (`candidate-studies.md`). Nothing in it is registered, approved or funded." | The finding's replacement paragraph (design chosen, not registered; 28 USD pilot; F1 B vs C at 0 USD, endpoint after A5; F2 S vs W and S vs S-nolock, H2 and H3 on E, Holm m = 2; H1 tested secondary; D held until A5; the study's B, C, D are not RC1's C and D; 10 dev briefs; T1-T6 sealed before A5, deciding once among full F2, H2 alone and no F2, and D; what the triggers read; n 100-150 when funded; F1 full brief count; register keeps the rest), with one wording adjusted: "T1 sets n: 100-150 briefs when F2 is funded." became "T1 sets n, within the cap that T5 sets from the sealed brief count: 100-150 briefs when F2 is funded." | REV-14 d preamble, sections 1, 12, 13, 14; triggers sections 1, 2, T1-T6, 5 ("Final n ... capped by T5's brief cap"), T5 "Cap on n"; amendments 001-004 (the D step guard can only drop D, so "whether D is added" still holds); register "O14 decided", "O01 decided" | adjusted (wording, no figure): the sealed rule caps the final n by T5's brief count, so "T1 sets n" alone was incomplete |
| F9 | Table row CS-1, ms:1169 | Question "... does scoped regeneration keep the rest intact and need fewer edits to reach an acceptable export than regenerating the whole song?"; status "Primary in the REV-14 draft; protocol drafted, not registered; a paid family, added only if an outcome-blind trigger is met" | Question "... does scoped regeneration under locks need fewer note edits to reach an acceptable export than regenerating the whole song (H2, primary), and does it keep locked material intact more often (H1, tested secondary)?"; status "Family F2 (paid). Primary H2 on E; protocol drafted, not registered; runs only if triggers T1, T2 and T5 hold after the paid pilot" | REV-14 d section 1 (H1 tested secondary, H2 primary); triggers section 5 step 1; register line 250 (same status, 7ea7e185a) | applied as written |
| F10 | Table row CS-2, ms:1170 | "Candidate; nested in CS-1" | "Family F2, primary H3 (S vs S-nolock on E); runs only if triggers T3 and T4 also hold, else "not run" and H2 is tested alone at two-sided α 0.025" | triggers section 5 steps 2-3 and "Analysis under H2 alone"; REV-14 d preamble (O01) | applied as written |
| F11 | Table row CS-11, ms:1179 | "Candidate; the working target; its primary costs 0 USD" | "Family F1 (0 USD primary, exact McNemar, endpoint chosen after A5); paid arm D held until A5 and added only if T6 and D's own pilot conditions hold" | triggers section 5 (D: T6, D failure share at most 0.20, n_fit with D at least 100); amendments 003-004 (D step guard and minimum 10 D cells, which can only drop D: covered by "D's own pilot conditions"); REV-14 d section 12 (exact McNemar); register line 549 | applied as written |
| F12 | Table rows CS-3, CS-5, CS-6, ms:1171, 1173, 1174 | "Candidate; needs a direct-notes arm and its validator" (CS-3); "Candidate" (CS-5, CS-6) | "Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set)", with "; needs a direct-notes arm and its validator" kept after it for CS-3 | register section 5 row "A second paid study beside option 3" and lines 545-547; REV-14 d line 748 | applied as written |
| F13 | Rejected designs, ms:1181-1187 | "... an album study (about 45 USD per album pair, so 10 albums exceed the cap); and any confirmatory design under 60 briefs." | "... an album study (about 45 USD per album pair, so 10 albums exceed the cap); any confirmatory design under 60 briefs; n above 150; a second paid study beside the chosen design; and using any outcome of the study itself to decide whether to fund its paid family. The paid family is funded only at n of at least 100." | register section 5 ("n above 150", "A second paid study beside option 3") and section 10 ("Never an input: any primary or secondary outcome of the 400 USD study itself"); triggers T1 threshold (n_fit at least 100) and section 6 | applied as written |
| F14 | What RC1 may inform, ms:1189-1192 | "RC1 may inform feasibility, mechanics, cost per cell and variance, never which answer to expect. RC1 effect estimates may inform conservative power sensitivity only." | "RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell, refusal shares and within-arm test-retest may appear only as labelled sensitivity rows beside the funding triggers and the power tables. They never change a trigger verdict and never set n. No contrast between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no matched W or S-nolock arm." | triggers section 6 (allowed and forbidden fields; "RC1 had no matched W or S-nolock arm"), T1 and T3 "Sensitivity only"; REV-14 d section 1 and section 12 (RC1 rows "never set n alone and are never pooled") | applied as written |
| F15 | What RC1 may inform, ms:1192-1197 | "... needs about 40 briefs for d_z 0.5 and about 111 for d_z 0.3." | Same sentence, then: "Under the protocol's central assumptions, with ties and no-output cells, both paid primaries are underpowered at any n the cap allows: H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19 and 0.29. A modest share of refused scoped plans can cancel or reverse H2. A null result will mean "not distinguishable at this n", never equivalence. The free F1 contrast is limited by how few briefs differ between arms, not by money (central power 0.35 at n = 100)." | REV-14 d section 12 (table: 40 at d_z 0.5, 111 at 0.3; central H2 0.26 / 0.38, H3 0.19 / 0.29; F1 B vs C 0.35 at n = 100; null wording) and section 11 (refusals can cancel or reverse H2); h2-h3-power-check.md verdict "agree" | applied as written; figures unchanged at rev d |
| R1 | Section 7.2 Revision, ms:934-936 | "after two, with full diagnostics rather than the product's codes (Section 5.8; counts from the lost raw record)." | "after two, with full diagnostics and hints rather than the product's codes and locations (Section 5.8; counts from the lost raw record)." | ms Table 7 and 5.8 wording (as the re-check states) | applied as written |
| R2 | Section 4.5, ms:460-462 | "Deviation items 36 and 37 (the RC1 exploratory supplement and the MIDI-lane reallocation, not evidence) were appended on main on 2026-12-09." | "Deviation items 36 (the RC1 exploratory supplement, reported apart and never pooled) and 37 (the MIDI-lane reallocation, not evidence) were appended on main on 2026-12-09." | deviations.md on main, item 36 ("exploratory, reported apart from the registered cells, and never pooled") and item 37 ("not evidence") | applied as written; paragraph re-wrapped (was ms:452, over-long) |
| I1 | Table 1 caption, ms:165-169 | "The edit-state and evaluation cells were re-checked against the papers in REV-07;" | "The edit-state and evaluation cells were re-checked against the papers in REV-07 (except three counts and details: 15 professionals, 21 participants, checker validated);" | rev16-factcheck-recheck.md I1 | applied as written; caption re-wrapped (was ms:161, over-long) |
| I2 | Table 11, ms:856 | (no row for item 36) | New row before the `new` row: "\| 36 \| RC1 exploratory supplement: owner-approved extra paid cells beyond the registered RP-031 and paid-supplement plans, fixed before any call; reported apart from the registered cells and never pooled into a registered estimate \| SLOT G \|" | deviations.md on main, item 36 ("recorded before any call"; "reported apart ... never pooled into a registered estimate") | applied as written |

Skipped: none.

## 3. Checks after the edit

| Check | Result |
|---|---|
| Every line ends in CRLF | yes: 1369 lines, 0 bare LF, 0 stray CR, file ends in CRLF |
| Lines equal to `## 5. Results` | 1 |
| `r6:` markers | 0 |
| HTML comments (`<!--`) | 0 |
| `[@key]` citations | 0 |
| Distinct identifiers (DOI_RE and ARXIV_RE of `scripts/experiments/citations.py`, with its normalisation) | 158 (73 DOI, 85 arXiv), as before |
| "Track A" / "Track B" occurrences | 0 before, 0 after; none touched |
| Old texts still present ("passes unchanged", "passes, with its wording", "When those arms run", "What the 400 USD study should test", "RC1 effect estimates", "may choose from", "about 400 run slots") | 0 each |
| Edited prose lines over 120 characters | 0 (table rows excepted) |
| RC1 outcome stated or presupposed | none. Every new RC1 mention is a scope or reading rule (what RC1 may inform, what is never read, that RC1 had no W or S-nolock arm, that item 36's results are reported apart). Section 10.3 stays under its "untested hypothesis" label; power figures are planning figures, and the null sentence is a reporting rule, not a result |
