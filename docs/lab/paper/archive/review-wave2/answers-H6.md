# RP-180 answers, H6 (C19 C20)

Applied 2026-12-05 against the verifier files `lit/review-round16-{rse,law,daw}.json` (code facts at f30c9b8d). Rows
marked "cross-group" were grouped elsewhere but change only C19 or C20, which only H6 writes; rse-03, rse-04 and rse-08
were added by the lead's instruction, law-02 and law-07 (C19 parts) by the answer agent as a reversible default.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| rse-01 | C20-R1 | b | C20-R1.revised_text, C20-R1.argument_note (revision 5) | arxiv:2509.05666 (C20-R1); arxiv:2402.07530 (C20-R1) | - | Humanisation (3 Gaussian draws, sine arc), contour_wave, groove/expectation/spectral/math engines named; X1 generate pairs and X8 contour_wave plans (25 uses in 23 of 183) depend on the runtime library; conclusion unchanged |
| rse-02 | C20 claim, C20-R1 | a+b | revised_claim, C20-R1.revised_text | - | arxiv:2312.13463 (C20-R1) | CI (windows-2022, VS 2022, Qt 6.8.3) vs study build (VS 2026, Qt 6.11.1): 21 corpus SMF hashes (2 contour_wave) + 26 composeSong hashes; one OS family, fixtures only; CI hash-only failures not checked; census in CI proposed |
| rse-03 (cross-group, H5) | C20-R4 | c | C20-R4.revised_text | arxiv:2512.00651 (C20-R4); arxiv:2008.01046 (C20-R1) | doi:10.1038/s41597-022-01710-x, doi:10.3233/DS-210053 (C20-R4) | Six gaps listed (no identifier/deposit, gitignored outputs, X8 outside manifest with absolute paths, X4 command pending, compiler unversioned, no manifest generator) |
| rse-04 (cross-group, H5) | C20-R1 | c | C20-R1.revised_text | - | - | 0 of 20 fixture hashes on a CRLF checkout, 20 of 20 after LF normalisation; .gitattributes chore is engineering's |
| rse-05 | C20-R1 | c | C20-R1.revised_text | - | - | Checked out/paper-exp/run1/x1_pairs.jsonl: fixture compiles hold booleans only; generate runs have mid_sha256 in x2_runs.jsonl |
| rse-08 (cross-group, H1) | C20-R4 | b | C20-R4.revised_text | - | - | Failed attempts keep an error string with code and position (verifier: partly) |
| law-08 | C20 claim | c | revised_claim | - | (FAIR4RS entry also notes law-08) | Per-class licence statement needed before release |
| law-01 | C19-R2 (and claim) | b | C19-R2.revised_text, revised_claim | - | arxiv:2505.20979, arxiv:2610.09075, arxiv:2601.21260 (C19-R2) | Statistic described (analysis.cpp:539-583, line 576); commonness-weighted baseline and adjudicated cases named for RQ19; Yuan et al. already a contrary entry with the correct five authors |
| law-03 | C19-R3 (and claim) | b | C19-R3.revised_text, revised_claim | - | arxiv:2603.26983, doi:10.1002/poi3.70041 (C19-R3) | Format fields exist, build writes none (smf.cpp:267-298, package.cpp:191); survival through import untested; Art. 50(2) open, no legal view |
| law-04 | C19-R1 (and claim) | b | C19-R1.revised_text, revised_claim | - | - | Model label only on agent patches and approvals (service.h:34-45, 84) |
| law-05 | C19-R1 | b (already answered) | none | - | arxiv:2604.24890 (C19-R1) | Sec 9 and R1 already say not tamper-evident; C2PA paper added as context |
| daw-05 | C19-R1 (and claim) | c | C19-R1.revised_text, revised_claim | - | arxiv:2609.40126 (C19-R1) | Per-revision whole-score records; note-level attribution needs a diff; Xiao says "difficult", not impossible |
| law-02 (cross-group, H2, C19 part) | C19 claim | c | revised_claim | - | - | 137 sequences not screened against any melody collection; public-domain screen = lower bound only |
| law-07 (cross-group, H2, C19 part) | C19 claim | b | revised_claim | - | - | "reference-overlap screen"; not a test of legal originality or similarity |

Totals: 14 rows recorded (a+b 1, b 7, c 6). Counted links added: 4 (C20-R1: Mikaitis et al., Antunes and Hill,
Timperley et al.; C20-R4: Siddiq et al.), all round-16 "supports", indirect, revision 5 with source_url and
cache_sha256. Contrary/context entries added: 10 (C19-R1 2, C19-R2 3, C19-R3 2, C20-R1 1, C20-R4 2); Cooper and Grimmelmann and
Yuan et al. were already present and were not added again.

Rejected or not added: arxiv:2409.11363 CORE-Bench (verifier: irrelevant to C20-R1); doi:10.3390/arts8030115 Sturm
et al. 2019 (no full text, irrelevant); doi:10.2139/ssrn.4013095 Asay 2022 (no full text, irrelevant);
arxiv:2404.12590 Cooper and Grimmelmann and doi:10.5334/tismir.151 Yuan et al. (already C19 contrary entries; not
duplicated).

## Not applied as decided (with reason)
- None withheld. rse-02's "a" part rests on the verifier's code check, not on a new link; the CI record of
  hash-only failures was not checked, so the claim says so.
- law-02 and law-07 were assigned to H2 but their C19 parts can only land in lit/C19.json; applied here as a
  reversible default. If H2's log also records them, keep one record (these entries say "row of group H2").

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
1. manuscript.md lines 398-401 (sec 5.1): replace "(logarithm and cosine in the Gaussian sampler, sine and cosine in
   four chaotic engines)" with "(default humanisation draws Gaussian timing, velocity and gate offsets and a sine
   phrase arc for every non-drum note; the wave contour, groove, expectation, spectral and math engines and four
   chaotic engines also call them)", and add "X1's generate pairs and X8 plans using contour_wave depend on this
   library; non-iterated uses change output only near rounding boundaries, iterated maps can diverge" (rse-01).
2. Lines 728-729 (sec 7.1) and 770-772 (limitation 10): add default humanisation and contour_wave to the list (rse-01).
3. Lines 848-849 (reproducibility statement): replace "weak evidence across two compilers on one operating system"
   with "CI (windows-2022, Visual Studio 2022, Qt 6.8.3) and the study build (Visual Studio 2026, Qt 6.11.1) pass the
   same 21 corpus and 26 song-composition MIDI hashes when CI is green: same-team agreement across two toolchains on
   one OS family, fixtures only; running the X1 and X8 censuses in CI is future work" (rse-02).
4. Reproducibility statement: add "X1 kept output hashes for its generate runs but not for its 60 fixture compiles"
   (rse-05) and "fixture hashes are of the LF repository files and fail on a CRLF checkout" (rse-04), and the six
   artifact gaps of rse-03 as pre-submission tasks.
5. Reproducibility statement: add "Code is MIT-licensed; model-written plans and run outputs fall under the
   providers' output terms and SoundFonts under their own licences; a per-class licence statement precedes release"
   (law-08).
6. Line 296 (sec 3.8) and lines 857-858 (Ethical considerations): replace "labelling AI involvement ... is left to the
   person" with "Both formats have standard places for such marks (MIDI copyright-notice and text meta-events;
   MusicXML identification fields); the pinned build writes none, and whether marks survive import was not tested.
   Machine-readable marking of AI-generated content is now a regulatory question in the EU (AI Act Art. 50(2)); we
   give no view on whether it applies to symbolic output of a research system" (law-03).
7. Line 2142 (Appendix RQ19 row): add "a commonness-weighted baseline and an adjudicated-case set (e.g. the 40 cases of
   Yuan et al. 2023) beside the synthetic controls; report the operating point" (law-01); rename "originality
   screening" to "reference-overlap screening" here and at line 2323 (law-07, H2 row).
8. Line 799 (sec 9): optional footnote that signed-manifest standards are not yet reliable as evidence either
   (Golaszewski et al. 2026, preprint) (law-05).
9. Sec 3.6 or sec 9: one sentence that the record labels a model only on agent patches and approvals and is per
   revision of the whole score, so it does not show which notes a person or a model wrote (law-04, daw-05).

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C19: B (unchanged). The claim is narrower (statistic described, regulation named, attribution limit stated) but
  gains no counted link; R1 still has no direct link and R2's error rate stays unmeasured.
- C20: B (unchanged). R1 gains three indirect counted links (Mikaitis et al., Antunes and Hill, Timperley et al.) and
  R4 one (Siddiq et al.), pending integration; the deterministic path is still measured on one machine and the CI
  observation covers fixtures only.
