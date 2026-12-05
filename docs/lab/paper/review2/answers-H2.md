# RP-180 answers, H2 (C03, C06, C13, C15)

Applied 2026-12-05 from `review2/objections.md` (Group H2) against `lit/review-round16-cc.json`,
`lit/review-round16-law.json` and `lit/review-round16-daw.json`. Files changed: `lit/C03.json`, `lit/C06.json`,
`lit/C13.json`, `lit/C15.json`. Every changed text field has a `wording_log` entry; every objection has a
`redteam_response` item (C03: `redteam_response.findings`; C06 and C13: `redteam_response.responses` and reason lists;
C15: reason lists). No reason deleted; all four reasons kept per claim.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| cc-01 | C13-R1 | b | reasons[C13-R1].revised_text; C13-R1 contrary | - | doi:10.1007/s11023-007-9066-2 (Ritchie 2007), doi:10.3389/frai.2020.00014 (Carnovalini and Roda 2020), arxiv:2611.14634 (Rossignol et al. 2026, preprint), all C13-R1 | R1 adds: read against a genre or corpus band, the metrics estimate conformity to a reference style (typicality-type diagnostics), not novelty, surprise or value; the tie to Ritchie's typicality is by analogy (his is class membership rated by people). All three verifier-partial, so context only. |
| cc-02 | C15 (claim), C15-R1; C06-R2 | c | C15.revised_claim; reasons[C06-R2].revised_text; C15-R1 contrary | - | arxiv:1612.04742 (Lattner et al. 2018), C15-R1 | Concession: bands, the reviser's rejection of guarded regressions and ranking on the same measures favour output close to the band, typical within the style; no novelty or surprise measure balances them; the pressure is unmeasured. Code facts per verifier (revision_specialist.cpp:66-74, 235-268 at the pin); some style bands are wide (0..1). Item recorded on C15-R1 and on C06-R2. |
| cc-06 | C03 (claim) | c | C03.revised_claim | - | - | Plan's share of the realised music stated as unmeasured; reasons for doubt with the verifier's caveats: 79 of 183 replayed plans carry validated constructs that change no notes (energy-ramp ends, cadence goals); the offline X2 prose parser (not an LLM plan) mapped 18 of 23 non-default genre briefs to one preset; 5 of 7 lead engines chord-blind in the lab sweep. Plan-sensitivity analysis on X8 named as future work. |
| cc-09 | C06 (claim) | b | none (record only) | - | - | Already answered (quality not shown; soundness limited to MGL validation and locks); typicality part handled under cc-02. |
| law-02 | C03 (claim) | c | C03.revised_claim | - | - | Concession kept; adds that the sequences in the 137 plans were not screened against any melody collection and that an offline screen against public-domain tune corpora gives a lower bound only. MusicLM, ChatMusician, Stober and Dornis recorded as context in the response note only (verifier: irrelevant to C03-R4). |
| law-07 | C13 (claim) | b | C13.revised_claim; C03.revised_claim (term) | - | - | C13 adds: similarity and diversity measures, including the reference-overlap screen, are corpus-relative diagnostics, not tests of legal originality or similarity. C03's "originality screen" renamed "reference-overlap screen" (same wording_log entry as law-02). |
| law-09 | C06 (claim) | b | C06.revised_claim | - | - | Claim adds: a similarity screen (such as the reference-overlap screen) is not a sound check and must not be a revision target. |
| daw-07 | C15-R4 | b | reasons[C15-R4].revised_text; C15-R4 contrary | - | doi:10.5334/tismir.100 (Deruty et al. 2022), C15-R4 | "Collisions" defined as pitch-range overlaps and part crossings in the score; tuning of pitched drum sounds against the bass and spectral masking after rendering stated as outside. Deruty entered with the verifier's correction (tuning of a pitched 808 kick, not masking). |

Totals: 8 objections answered (b 5: cc-01, cc-09, law-07, law-09, daw-07; c 3: cc-02, cc-06, law-02). New counted
links 0 (no H2 candidate had verdict "supports"). Contrary/context entries 5 (C13-R1: Ritchie, Carnovalini and Roda,
Rossignol et al.; C15-R1: Lattner et al.; C15-R4: Deruty et al.).

Rejected or not used candidates:
- doi:10.1145/2967506 (Agres, Forth and Wiggins 2016): no full text (bot check); verifier irrelevant.
- doi:10.5920/jcms.2017.09 (Sturm and Ben-Tal 2017): no full text; verifier irrelevant; not cited in any cc objection.
- arxiv:2211.08856 (Chemla-Romeu-Santos and Esling 2022): verifier irrelevant to C15-R1 (position on training objectives).
- arxiv:2301.11325 (MusicLM), doi:10.18653/v1/2024.findings-acl.373 (ChatMusician), doi:10.5334/tismir.258 (Stober and
  Dornis 2026): verifier irrelevant to C03-R4; named as context in the law-02 response only, per decision.
- doi:10.1109/iri69576.2026.00069 (Galajda and Hua 2026): no full text; irrelevant.
- arxiv:2404.12590 (Cooper and Grimmelmann) and doi:10.5334/tismir.151 (Yuan et al. 2023): verified for C19 (group H6),
  not entered here.
- arxiv:2610.09075 (Koutsikos et al. 2026): verifier partial for C19-R2; law-09's figures misstated; not entered on C06.

`python -I tools/test_integrate_redteam.py`: ok.

## Not applied as decided (with reason)
- cc-01: the referee's "every MidiGenesis metric is a typicality measure" and "SPECS in Carnovalini and Roda" not adopted
  (verifier: beyond Ritchie and the code; SPECS absent from the review). The decision already excluded both; R1 says
  "typicality-type diagnostics" and marks the tie to Ritchie as an analogy.
- cc-06: the decision's "5 of 7 lead engines place scale degrees without consulting the chord" is stated as a lab-sweep
  finding ("in a lab sweep"), since the verifier ties it to docs/lab/params/REPORT.md and to placeMotif at the pin;
  "79 of 183 ... change no notes" scoped to energy-ramp ends and cadence goals, and the 18 of 23 to the offline X2 parser.
- law-07: the decision names "C19 and lead"; for H2 only C13's claim sentence and the C03 term rename were applied. The
  referee's "70-75% only at cutoffs fitted on the same cases" is not used (verifier: false in part).
- law-09: no numbers from Koutsikos et al. used (verifier corrections; it belongs to C19-R2).
- cc-02: Lattner et al. is context only; the verifier calls its use as evidence of selection pressure overstated.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:818-820 (Section 9, "Not that generated melodies are free of memorised material", law-02): append
  "We did not screen these sequences against any melody collection; an offline screen against public-domain tune
  corpora would give only a lower bound, since the models' training data are unknown." Add the screen as future work
  (Section 8 or 5.9) with reference collections and cutoff named in advance.
- manuscript.md:632-648 (Section 5.9, Table 8) or Section 8 (cc-06): add "How much of the realised music the plan
  determines, as against engine strategies and the genre preset, was not measured; planned: a plan-sensitivity analysis
  on the X8 plans (between-plan distance at one seed against between-seed distance for one plan, per preset)."
- manuscript.md:159-164 (Section 2.4, cc-01): add Ritchie (2007) and Carnovalini and Roda (2020): computational-creativity
  evaluation separates typicality from quality and novelty; MidiGenesis metrics read against a band are typicality-type
  diagnostics, not measures of novelty, surprise or value. Do not cite SPECS to Carnovalini and Roda.
- manuscript.md:796-798 (limitation 13, cc-02): already present; no change needed. manuscript.md:894 (Ethical
  considerations) may point to limitation 13.
- manuscript.md:822-825 and :2336 ("Not originality or legal non-infringement", law-07): add "Similarity and diversity
  measures are corpus-relative diagnostics, not tests of legal originality or similarity." The rename to
  "reference-overlap screening" is already done at :308, :328, :686, :854, :2180, :2360.
- Section 8 or the C06 statement in Section 3 (law-09): add "A similarity screen is not a sound check and must not be a
  revision target."
- manuscript.md:1875 (Appendix G.7, daw-07): "register collisions" -> "register collisions (pitch-range overlaps and part
  crossings in the score; pitched drum sounds and spectral masking after rendering are not seen)".

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
No counted links changed, so the direct/counted figures are those of the RP-179 register.
- C03: B (unchanged). Every reason has counted links, R4 has no direct link and the claim declares its studies small;
  all majors answered by concession (cc-06, law-02). cc proposes C (design properties; plan share unmeasured); the
  mechanical rule gives B.
- C06: A by the mechanical rule (direct links in every reason; law-09 and cc-09 minor; cc-02 conceded as a side effect
  in R2's text, not a concession of the reason). cc proposes B; the lead may judge R2's added concession as "a reason
  conceded", which would give B.
- C13: B (unchanged; R1 conceded).
- C15: A by the mechanical rule (direct in every reason; cc-02 answered by a claim-level concession, daw-07 wording).
  cc proposes B; if the lead reads the typicality concession as the claim declaring a limit of its evidence, B.
