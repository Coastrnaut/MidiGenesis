# RP-179 answers, G2 (C14, C15, C17)

Applied 2026-12-04 from `peer-review/objections.md` (Group G2) against `lit/review-round15-mir.json`,
`lit/review-round15-stats.json`, `lit/review-round15-hci.json` and `lit/review-round15-ethics.json`. Files changed:
`lit/C14.json`, `lit/C15.json`, `lit/C17.json`. Every changed text field has a `wording_log` entry; every objection
has a `redteam_response` item (C14: claim-level `redteam_response.responses`; C15: claim-level
`redteam_response.claim_level` and reason lists; C17: reason list of C17-R1).

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| mir-01 | C17-R1 | a+b | C17-R1 links, contrary, revised_text; C17.revised_claim | arxiv:2612.00553 (Aria-Structure), C17-R1 | arxiv:2510.05881 (SFS), arxiv:2512.11348 (PhraseLDM), arxiv:2604.05343 (Anchored Cyclic Generation), all C17-R1 | R1 now: an explicit plan is one coordinating mechanism among several; a section layout given to a learned model recovers part of the gap without an LLM plan (SFS 0.111 against flat 0.041; real 0.330); no study shows a plan beating the alternatives. Aria base model 33% of 24 human judgements (verifier). SFS entered as context, not a counted link (see below). PhraseLDM length accuracy and Anchored MOS not used as structure evidence (verifier: overstated). |
| mir-04 | C15 (claim), C15-R1 | c | C15.revised_claim; C15-R1 contrary | - | doi:10.1609/aies.v9i3.43269 (Missing Melodies, AIES 2026), C15-R1 | Claim adds: measures assume 12-tone equal temperament, major/minor functional tonality, chord labels and a regular metre; bands do not transfer to modal, microtonal or non-functional repertoires. Missing Melodies cited for data skew only (verifier: partial). C13 part done by G1. |
| mir-06 | C15-R2 | b | C15-R2 revised_text, links | arxiv:2609.32788 (MotiGen), C15-R2 | - | Counts need a chance base rate: 36.8% without a motif prompt against 92.3% with it, pooled over 24 common, mid and rare motifs (verifier corrected 'common motifs'). MotiGen verified supports, direct. |
| mir-07 | C15-R3 | a | C15-R3 links | arxiv:2610.02837 (Fathi 2026), C15-R3 | - | Verifier: supports, indirect. R3 text unchanged (it already asks for measures separating formal repetition from loops). |
| mir-08 | C17-R1 | c | C17.revised_claim | - | - | Claim adds: no long-range recurrence measure has been computed on MidiGenesis output, so where the plan route lands next to learned generators is unknown. |
| hci-05 | C17-R1 | a | none (redteam_response only) | - | - | Verifier: Wu et al. (arxiv:2611.19203) and Wang and Pushkarna (arxiv:2611.21405) irrelevant to R1; answered by C17's existing scope (plans as machine-checkable targets). |
| hci-09 | C15 (claim) | b | C15.revised_claim | - | - | 'controllable' now 'settable by the generator', with 'not user controllability as people rate it, which is untested'. |
| stats-01 | C14 (claim) | c | C14.revised_claim | - | - | X7 conceded with the verifier's corrected framing: E(10,5) = 8.13, X7 median 8 (range 5-10), so the nondominated count carries no information. The rerun part is not adopted as written (see below). |
| ethics-06 | C14 (claim) | b | C14.revised_claim | - | - | Claim adds: the composite's weights are value choices the developers wrote per genre preset, not fitted to listener ratings; a fixed weighting hides which trade-offs count, a front leaves that to the person choosing. Checked in `src/analysis/analysis.cpp` (main, `genreWeightProfiles`: hand-written integer emphases per preset). |

Totals: 9 objection answers recorded (a 2, b 3, c 3, a+b 1). New counted links 3 (C17-R1: Aria-Structure; C15-R2:
MotiGen; C15-R3: Fathi). Contrary/context entries 4 (C17-R1: SFS, PhraseLDM, Anchored Cyclic Generation; C15-R1:
Missing Melodies). `python -I tools/test_integrate_redteam.py`: ok; `integrate.redteam_side` on C14, C15, C17:
0 unanswered, no unknown shapes. JSON re-serialised byte-identically apart from the edits (indent 1, ensure_ascii off,
C17 CRLF kept).

## Not applied as decided (with reason)
- mir-01, SFS on C17-R1: the decision says add SFS as a counted (supports) link. The round-15 verifier has SFS entries
  only for C02-R1 and C13-R1 (supports), none for C17-R1, so under the brief's rule it cannot count there. Entered as
  a context entry on C17-R1 with the verified numbers; its figures are used in the R1 text and claim. To count it,
  the lead needs a C17-R1 verifier entry.
- stats-01, rerun: the decision text ('X7 is uninformative'; the claim's own condition was not met) is applied. The
  referee's further point, that the planned rerun cannot test C14 as designed, is not adopted: the stats verifier
  rates it overstated, since E11's primary endpoint is the adherence of each ranker's top pick and the nondominated
  share is a secondary endpoint. The design point goes to engineering: with five independent objectives a pool of 32
  has 20.2 nondominated candidates in expectation (simulation median 20, range 13-27), so the E11 secondary endpoint
  and any Pareto-front ranker would be saturated unless the objectives are reduced to two or three with measured
  conflict (E11 already records a per-pool conflict diagnostic). This log is the hand-off; no message was sent.
- hci-05: nothing added (both works irrelevant per verifier), as decided.
- Anchored Cyclic Generation: the referee's venue 'Findings of ACL 2026' is not confirmed (verifier identity
  mismatch); entered as an arXiv v1 preprint.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:586 (Table 8, X7 rerun 'Four rankers on 48 pools of 32 candidates') and sec 5.7 (lines 457-466, which
  already give 8.13): add that with five objectives 20.2 of 32 are expected nondominated, so the rerun's
  nondominated-share endpoint (secondary) needs two or three objectives with measured conflict; the primary adherence
  endpoint is unaffected.
- manuscript.md:254 and 1341 (sec 3.7, E.7, 'weight profile chosen by the genre preset'): add that the weight
  profiles were written by hand per preset, encode the developers' preferences, and are not fitted to listeners
  (ethics-06 proposed wording).
- manuscript.md:2037-2050 (I.1.1 Construct validity) or sec 7: the mir-04 scope sentence (12-tone equal temperament,
  major/minor functional tonality, chord labels, regular metre) is the lead's per mir-04; C15 and C13 now carry it.
- sec 8/9 or sec 10 future work item 2: mir-08 concession, 'No long-range structure measure was computed on realised
  plans against a human reference; the plan route is not compared with learned full-song generators.' Sec 9 has no
  matching sentence today.
- Related work (sec 2) where C17's alternatives are discussed: no 'Museformer'/'TOMI' passage found in manuscript.md;
  if the lead adds one, name layout-conditioned learned models (SFS) and Aria-Structure's 33% return.
- No manuscript line uses 'controllable' for C15 (grep found none); nothing to change for hci-09.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C14: B (unchanged). R1 1/2, R2 2/5, R3 1/4, R4 0/4 direct/counted; no links added. Majors stats-01 answered by
  concession; the claim already reads as a conditional the paper's own X7 did not meet. A lead reading that treats the
  X7 concession as making C14 design rationale would give C.
- C15: A (unchanged by the mechanical rule). R2 4/4 once MotiGen (direct) is integrated (was 3/3); R3 3/5 with Fathi
  (indirect). mir-04 (major) answered by a scope concession at claim level; no reason is conceded. If the lead counts
  the scope concession as a conceded claim, B.
- C17: B (unchanged). R1 4/5 once Aria-Structure (indirect) is integrated (was 4/4); R2 still conceded; mir-01 major
  answered. The mir-08 concession keeps the plan's own effect untested, which the claim already said.
