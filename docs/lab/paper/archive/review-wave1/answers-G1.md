# RP-179 answers, G1 (C02, C13, C16)

Applied 2026-12-04 from `peer-review/objections.md` (Group G1, plus the C13 part of mir-04) against
`lit/review-round15-mir.json` and `lit/review-round15-stats.json`. Files changed: `lit/C02.json`, `lit/C13.json`,
`lit/C16.json`. Every changed text field has a `wording_log` entry; every objection has a `redteam_response` item.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| mir-02 | C13-R1 | a | links; revised_text; argument_note (revision 8) | arxiv:2510.05881 (SFS), C13-R1; arxiv:2612.00553 (Aria-Structure), C13-R1 | - | Both supports (indirect) in review-round15-mir. Numbers from the verifier: SI16+ 0.041 vs 0.111/0.086, overall 3.36 vs 3.14/3.02; Aria return rho 0.84 (p = 0.014, n = 7), cfg-static 67%/58% return, win 0.50. |
| mir-04 (C13 part) | C13 | c | revised_claim; gaps | - | - | Scope sentence added: 12-tone equal temperament, major/minor functional tonality, chord labels, regular metre. Missing Melodies left to G2 (C15-R1), not cited in C13. |
| mir-10 | C16 | b | revised_claim | - | - | PATCH VELOCITY, MGL-note and energy-scaling routes, +-10%, 0.01 BPM and the staged clamp removed from the claim; they already stand in C16-R3 argument_note and C16-R4 revised_text/argument_note. Claim keeps one pointer: not every component treats the ranges as soft (C16-R4). No MG ids were in the claim text. |
| mir-11 | C13-R1 | b | contrary; note | - | acl:2026.nlp4musa-1.5 (Kumar et al. 2026), C13-R1 | Verifier: partial (two automatic metrics disagree, no listeners). Context only, not counted. |
| stats-02 | C13 | b | revised_claim; C13-R1 revised_text and argument_note | arxiv:2509.00051 (Kader and Karmaker), C13-R1 | - | 'Commonly' removed from claim and R1 argument note. Claim now lists 4 symbolic, 7 and 12 audio systems and one symbolic 7-variant construct study, and says 4 or 7 systems establish neither agreement nor disagreement. Not adopted: 'the only symbolic evidence is the 4-model study' (false per verifier). |
| stats-04 | C13-R1 | b | revised_text; argument_note; gaps | - | doi:10.1177/1948550617697177 (Lakens 2017), C13-R1 | 'X6 checked five' now 'X6 ran only a sensitivity screen on five pitch metrics (one full shuffle and a fixed 0.05 tolerance, not an equivalence test), a partial check'. Not adopted: 'not discriminant validity' (overstated per verifier; invariance is a discriminant-type check, stated in the argument note). |
| stats-11 | C02-R1 | b (already answered, made explicit) | revised_text; argument_note; note | arxiv:2510.05881 (SFS), C02-R1 (direct; verified mir candidate, not an objection of this group) | arxiv:2611.21809 (Silveira et al. 2026, LAMIR workshop), C02-R1 | R1: 'each on few samples per model (15 listeners on three song sets ...; 57 participants on three selected samples per model), so the ratings generalise to those samples rather than to the models'. The 15-listener detail (three sets each) checked in the Compose & Embellish PDF, Sec 4.5. |
| stats-12 | C16 | b | revised_claim | - | - | 'by construction at the levels the engine actually distinguishes (X3: fractional density levels were truncated to integers without warning, and energy gave identical output for every value from 0 to 0.5)'; matches manuscript sec 5.3. |

Totals: 8 objection answers recorded (a 1, b 6, c 1). New counted links 4 (C13-R1: SFS, Aria-Structure, Kader and
Karmaker; C02-R1: SFS). Contrary/context entries 3 (C13-R1: Kumar et al., Lakens; C02-R1: Silveira et al.).
`python -I tools/test_integrate_redteam.py`: ok; `integrate.redteam_side` on the three files: 0 unanswered, no
unknown shapes.

## Not applied as decided (with reason)
- PhraseLDM (arxiv:2512.11348) on C13-R3: verifier verdict irrelevant (nobody optimised SRS; capacity change raised the
  metric with copying). Not added. Its mir-02 sentence ('rose with latent size 0.161 to 0.273') is overstated per the
  verifier and is not used.
- Aria-Structure from the stats referee (C13-R1): stats verifier rated the referee's wording partial (specificity gap
  named instead of the return rate; win 0.46 instead of 0.50). The work is added once, as a link through the mir
  verifier's supports entry, with the corrected values; no duplicate contrary entry.
- Directness: SFS and Aria-Structure on C13-R1 follow the verifier's "indirect". The C13 directness rule (measured on
  symbolic music or music generation = direct) would make both direct; left indirect as the conservative reading, for
  the lead to settle.
- Kader and Karmaker locator: the stats verifier gives Sec 4.1 "p.6"; in the verified PDF Sec 4.1 and 4.3 are on PDF
  page 9 (as in the existing C02-R1 entry). Locator written as PDF p.9.
- mir-10 says "move into argument_note": C16 has no claim-level argument_note, and the details are already in the
  C16-R3 and C16-R4 fields, so they were removed from the claim only.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:923 (C02, sec 2/App.): 'The studies are few and unreplicated' - add 'and rated on few samples per
  model (three selected samples in Wang et al. 2024)'. Optionally add SFS as one more structure-score study whose
  flat baseline was rated higher on overall quality.
- manuscript.md:253-254 and 1304-1307 (C13, sec 3.7 / E.7): add the mir-04 scope sentence (pitch measures assume
  12-tone equal temperament, major/minor functional tonality, chord labels and a regular metre). The lead owns the
  manuscript scope sentence per mir-04.
- manuscript.md:1305-1307 (C13): 'agreement with listeners at the level of systems' - if the manuscript elsewhere says
  metrics commonly agree with listeners, use 'in the few comparisons made (4, 7 and 12 systems)'. No 'commonly'
  found in the manuscript; assertionoutline.md:650 and :663 carry it and are regenerated from lit/C13.json.
- manuscript.md:631-634 (construct validity) and sec 5.6: if X6 is described as checking constructs, say 'sensitivity
  screen (one full shuffle, fixed 0.05 tolerance, not an equivalence test)'.
- manuscript.md:384-395 (sec 5.3) already states the X3 truncation and energy dead zone; no change. C16's removed
  implementation details stay in sec 3.3 (manuscript.md:1215-1217), where they belong.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C02: B (unchanged). R1 4/4 direct counted once SFS is integrated (was 3/3); the claim still declares few,
  unreplicated studies; stats-11 answered.
- C13: B (unchanged). R1 1/9 (conceded); majors mir-02, mir-04, stats-02, stats-04 answered. If the lead applies the
  C13 directness rule to SFS and Aria-Structure, R1 becomes 3/9; grade stays B (R1 conceded).
- C16: A (unchanged). Counts unchanged; the narrowing restates a construction limit already conceded in the
  counterargument; mir-10 and stats-12 are minor and answered.
