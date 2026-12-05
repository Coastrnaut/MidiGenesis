# Claim strength register (RP-179)

Grades follow the A-D rubric in `specs/rp-179-peer-review-panel/spec.md` (Clarifications), applied mechanically so
that before and after use the same rule:

- **A**: every reason has at least 2 direct counted links, no reason is conceded, the claim text does not itself
  declare its evidence few, unreplicated or preprint-only, and no major objection is unanswered.
- **B**: every reason has at least 1 counted link, but some reason has fewer than 2 direct links, or a reason is
  conceded, or the claim declares its evidence few or unreplicated; every major objection is answered.
- **C**: the claim or a reason is stated as design rationale or a design property rather than an empirical finding,
  or a reason has no direct counted link and the claim rests on design; every major objection is answered.
- **D**: a major objection is unanswered, or a reason has no counted link.

"Direct" is the verifier's directness on counted links in `evidence-register.json`. Counts are direct/counted per
reason (R1..R4) at the time of grading.

## Before the panel (2026-12-04, from current files)

Bookkeeping fix before grading: three red-team responses (C08-R3, C18-R1, C18-R4) were answered by narrowing but
had no answer-type code, so the register listed them as unanswered; they were tagged `b`.

| Claim | R1 | R2 | R3 | R4 | Grade | Basis |
|---|---|---|---|---|---|---|
| C01 | 5/5 | 2/4 | 1/4 (conceded) | 4/4 | B | R3 conceded; claim names two preprints as the comparative evidence |
| C02 | 3/3 | 3/3 | 4/5 | 6/7 | B | direct throughout, but the claim states few, unreplicated studies |
| C03 | 1/7 | 4/4 | 1/4 | 0/6 | B | R4 has no direct link; R1 and R3 mostly indirect |
| C04 | 2/7 | 3/8 | 1/4 | 2/3 | B | R3 one direct link; mostly indirect |
| C05 | 1/3 (conceded) | 2/3 | 4/5 | 4/4 (conceded) | B | two conceded reasons; evidence from text and code agents only |
| C06 | 3/3 | 5/6 | 6/7 | 4/5 | A | direct in every reason |
| C07 | 1/4 | 1/5 (design property) | 0/3 | 2/4 | C | R2 conceded to a design property; R3 no direct link |
| C08 | 1/3 | 1/4 | 1/4 | 4/4 (conceded) | B | one direct link in R1-R3; R4 conceded |
| C09 | 0/3 | 3/5 | 2/4 | 0/3 | C | "is designed to support"; R1 and R4 no direct link |
| C10 | 3/6 | 2/6 | 6/8 | 2/4 | C | claim declared design rationale; no traffic capture |
| C11 | 2/4 | 4/4 | 3/4 | 3/3 | C | claim declared design rationale |
| C12 | 5/10 | 4/6 | 2/6 | 5/7 | A | direct in every reason; holds by construction |
| C13 | 1/6 (conceded) | 5/7 | 2/5 | 3/9 | B | R1 conceded |
| C14 | 1/2 | 2/5 | 1/4 | 0/4 | B | R4 no direct link |
| C15 | 5/5 | 3/3 | 3/4 | 2/3 | A | direct in every reason |
| C16 | 4/4 | 3/4 | 2/4 | 2/6 | A | direct in every reason |
| C17 | 4/4 | 1/3 (conceded) | 5/7 | 3/3 | B | R2 conceded |
| C18 | 3/4 | 2/4 | 0/4 | 4/5 | C | "could state": design rationale; R3 no direct link |
| C19 | 0/3 | 3/3 | 1/4 (conceded) | 4/7 | B | R1 no direct link; R3 conceded |
| C20 | 3/4 | 4/4 | 4/4 (conceded) | 2/6 (conceded) | B | R3 and R4 conceded; one machine |

Totals before: A 4, B 11, C 5, D 0.

## After the panel (2026-12-04, after integration of all six answer groups)

Same rubric and counting as above (direct/counted per reason from `evidence-register.json` after `tools/integrate.py`).
Thirteen links were added, all through round-15 "supports" verdicts (372 to 385 counted). Aria-Structure on C13-R1
stays uncounted because its two verifiers split (mir: supports; stats: partial); integration keeps the conservative
verdict. All 63 objections have a recorded answer (`objections.md`); no claim is left with an unanswered major
objection, so no claim is D.

| Claim | R1 | R2 | R3 | R4 | Before | After | Strongest objection | Answer | Remaining weakness |
|---|---|---|---|---|---|---|---|---|---|
| C01 | 5/5 | 2/5 | 1/5 | 4/4 | B | B | agents-01: plan-then-execute is an established pattern (PAL, Logic-LM) | a+b: Logic-LM and Geng counted; the claim names the pattern and limits novelty to the music instance; LLM-Modulo cited as a position against | comparative evidence is two preprints; no constrained-decoding arm; 44 failed Qwen cells unclassified |
| C02 | 4/4 | 3/3 | 4/5 | 6/7 | B | B | stats-11: rated structure evidence rests on a few selected samples | b: SFS counted on R1; claim says few samples per model | studies few and unreplicated, structure measures unvalidated |
| C03 | 1/7 | 4/4 | 1/4 | 0/6 | B | B | ethics-01: LLM-written motifs enter the notes; "training-free" hides it | c: "training-free" scoped to the engines; cultural scope stated (Western idioms, 12-TET, functional tonality) | R4 has no direct link; memorised-motif screening not run |
| C04 | 2/7 | 3/8 | 1/4 | 2/3 | B | B | agents-03: at matched budgets roles add no accuracy | b: partitioning claimed only as an organisational device; Yang et al. and PACE as contrary entries | most links indirect; three are human-in-the-loop studies |
| C05 | 1/3 | 2/3 | 4/5 | 4/4 | B | B | agents-04: deterministic is not sound | b: soundness only for MGL validation and lock checks | two conceded reasons; text and code agents only |
| C06 | 3/3 | 5/6 | 6/8 | 4/5 | A | A | agents-04/07: metric guards unsound; SCoRe shows trained self-correction works | b: soundness limited to MGL validation and locks; self-correction evidence dated to models not trained for it; repair-turn counts cited as observation | whether Claude or Qwen are trained to self-correct is not known; held A by the mechanical rule |
| C07 | 1/4 | 1/5 | 0/3 | 2/4 | C | C | systems-02: locks bind roles, and the CLI acts as the person, so an agent with a shell can unlock | c: conceded; lock scope stated (tracks, notes, chords, sections, bar ranges); RevGuard as the closest measured comparison (context) | design property; X4 cannot show agent-proof locking; no completion or false-refusal measure |
| C08 | 1/3 | 1/4 | 1/4 | 4/4 | B | B | hci-03: "editable" untested; MusicXML drops data silently | b+c: "standard-format"; no export opened in a DAW; MusicXML losses listed | format-level support only |
| C09 | 0/3 | 3/5 | 2/4 | 0/3 | C | C | hci-04: branches and refusals untested with people | c (recorded) | design rationale; R1 and R4 have no direct link |
| C10 | 3/6 | 2/6 | 6/8 | 2/4 | C | C | ethics-05: tool-using roles sent note content | b: "fewer categories" limited to prompt and turn text; song.notes disclosed | no traffic capture |
| C11 | 2/5 | 4/5 | 3/4 | 3/4 | C | C | agents-05: no evaluation; aliases make comparisons drift | c: design rationale; recorded names can be aliases; Yuan, Abraham and Bucknall, Lian counted | no evaluation of the benefit |
| C12 | 5/10 | 4/6 | 2/6 | 5/7 | A | **B** | agents-06/systems-04: the money bound is an estimate; transport resend untested | b: by construction only request count and declared output are bounded; overruns recorded after the call; at-most-once at the application layer | two narrowed reasons carry concessions (lowered from A) |
| C13 | 1/8 | 5/7 | 2/5 | 3/9 | B | B | stats-02: "commonly agree with listeners" overstated | b: the few comparisons (4, 7, 12 systems) named; X6 called a sensitivity screen; SFS and Kader counted | R1 conceded; Aria-Structure uncounted (verifier split) |
| C14 | 1/2 | 2/5 | 1/4 | 0/4 | B | B | stats-01: X7 is uninformative (8.13 of 10 non-dominated by chance) | c: conceded in the claim and in sec 5.7; rerun's secondary endpoint needs few, conflicting objectives | R4 has no direct link; the claim's own condition was never met |
| C15 | 5/5 | 4/4 | 3/5 | 2/3 | A | A | mir-04: pitch measures assume 12-TET and functional tonality | c (scope): stated in the claim; MotiGen and Fathi counted | scope concession at claim level; held A by the mechanical rule |
| C16 | 4/4 | 3/4 | 2/4 | 2/6 | A | A | stats-12: X3 truncation and energy dead zone | b: named in the claim's reasons | holds by construction only |
| C17 | 4/5 | 1/3 | 5/7 | 3/3 | B | B | mir-01: layout-conditioned learned models recover structure without an LLM plan | a+b: Aria-Structure counted; SFS, PhraseLDM, Anchored Cyclic as contrary entries; plan named one mechanism among several | R2 conceded; no long-range measure on MidiGenesis output |
| C18 | 3/4 | 2/4 | 0/4 | 4/5 | C | C | mir-05: no generated-album study exists | c: relabelled a design proposal (owner rule keeps the claim) | R3 no direct link; RQ18 not run |
| C19 | 0/3 | 3/3 | 1/4 | 4/7 | B | B | ethics-01: memorised melodies are neither screened nor traced | c: conceded in the claim; "auditable" means inspectable, not tamper-evident | R1 has no direct link |
| C20 | 3/5 | 4/4 | 4/4 | 2/6 | B | B | systems-03: libm transcendental functions can differ across runtimes | c: conceded in R1 and the manuscript; Plesser counted; "reproducible" defined as repeatability | one machine; no outside re-execution yet |

Totals after: A 3 (C06, C15, C16), B 12, C 5, D 0 (before: A 4, B 11, C 5, D 0).

Reading the change: the panel made claims narrower rather than weaker in evidence. Thirteen reasons gained a counted
link and none lost one; one claim (C12) dropped from A to B because two reasons now state what is only estimated or
untested. C06 and C15 keep A only under the mechanical rule; a strict referee could put both at B (C06: soundness now
limited to two checks; C15: claim-level scope concession).

## Round 2 (RP-180, 2026-12-05, after the second review wave and the fact audit)

Same rubric, with one stated tightening: a claim-level concession (answer type c written into the claim text) now
counts like a conceded reason, so it caps the claim at B. Under round 1, C15 kept A with a claim-level scope
concession; under this reading it would have been B. Counts are direct/counted per reason from
`evidence-register.json` after `tools/integrate.py` (385 to 392 counted links). Seven links were added through
round-16 "supports" verdicts with accurate findings: Lattner et al. 2018 (C02-R1, direct), Blinn et al. 2024 (C05-R1),
Fu et al. 2026 (C11-R1) and four reproducibility studies (C20-R1 three, C20-R4 one), all indirect except Lattner. Two
"supports" verdicts with a finding the verifier rated only partly accurate do not count: Chavan 2026 (C01-R2, kept as
an uncounted link) and Sousa et al. 2018 (C04-R4 and C07-R1, kept as context). All 49 second-wave objections have a
recorded answer (`review2/objections.md`, answer logs `review2/answers-H1..H6.md`); none is left unanswered, so no claim
is D. The referees were LLM agents with assigned lenses, not people.

| Claim | R1 | R2 | R3 | R4 | Round 1 | Round 2 | Strongest new objection | Answer | Remaining weakness |
|---|---|---|---|---|---|---|---|---|---|
| C01 | 5/5 | 2/5 | 1/5 | 4/4 | B | B | pl-01: "typed plan" overstates the discipline | b: "schema- and range-validated language"; what is checked is stated (syntax, names, ranges; P019 can fail after validation) | R3 conceded; Chavan uncounted; two preprints carry the comparison |
| C02 | 5/5 | 3/3 | 4/5 | 6/7 | B | B | cc-10: rated structure evidence is narrow | a: Lattner et al. 2018 counted (direct) on R1 | studies few and unreplicated |
| C03 | 1/7 | 4/4 | 1/4 | 0/6 | B | B | cc-06: how much of the music the plan determines is unmeasured | c: conceded in the claim; plan-sensitivity analysis named as future work; 137 model-written sequences unscreened (law-02) | R4 no direct link; the cc referee proposed C, the mechanical rule gives B |
| C04 | 2/7 | 3/8 | 1/4 | 2/3 | B | B | daw-09: "coordination" undefined | b: onset alignment against shuffled pairings and pitch-range overlap; Sousa et al. as context on semantic conflicts | mostly indirect links |
| C05 | 1/4 | 2/3 | 4/5 | 4/4 | B | B | pl-07: X8's repair turns sent more than the product sends | b: the product sends codes and locations only, so 125 of 183 does not transfer; Blinn counted on R1 | two conceded reasons |
| C06 | 3/3 | 5/6 | 6/8 | 4/5 | A | **B** | cc-02: guards, reviser and ranking favour typical output | c: conceded in C06-R2 and limitation 13; a similarity screen is not a sound check (law-09) | selection pressure toward typicality unmeasured |
| C07 | 1/4 | 1/5 | 0/3 | 2/4 | C | C | daw-01: whole-head refusal fails interleaved editing | b: guarantee stated for turn-taking or branch-based work; promotion by three-way merge untested under interleaving | R3 no direct link; locality from substreams untested (pl-06, c) |
| C08 | 1/3 | 1/4 | 1/4 | 4/4 | B | B | pl-04: the roundtrip is not plan recovery | b: stated as note serialisation into an engine-free plan in the abstract, thesis, 5.5 and 5.8; quotient lenses as context | R4 conceded; export not opened in a DAW; no AI-involvement marks (law-03) |
| C09 | 0/3 | 3/5 | 2/4 | 0/3 | C | C | daw-04: transfer means MidiGenesis to MidiGenesis only | b: stated; history, branches, locks and provenance do not survive DAW export; one machine (rse-09) | design rationale; R1 and R4 no direct link |
| C10 | 3/6 | 2/6 | 6/8 | 2/4 | C | C | law-06: consent is not a rights check | b: consent records agreement to send, not rights to the material | no traffic capture; network field declared from code (rse-11) |
| C11 | 2/6 | 4/5 | 3/4 | 3/4 | C | C | rse-07: run records lack sampling parameters, weights checksum and runtime version | c: conceded in the claim and R2; capability default "assumed" stated (pl-09); Fu counted | no evaluation of the benefit |
| C12 | 5/10 | 4/6 | 2/6 | 5/7 | B | B | daw-06: interactive latency is a cost | c: added to the costs, unmeasured | money bound an estimate; transport resend untested |
| C13 | 1/8 | 5/7 | 2/5 | 3/9 | B | B | cc-01: band-read metrics measure typicality, not novelty or value | b: stated as typicality diagnostics; Ritchie, Carnovalini and Roda, Rossignol as context; corpus-relative, not legal (law-07) | R1 conceded |
| C14 | 1/2 | 2/5 | 1/4 | 0/4 | B | B | cc-07: no music selection test | b (already answered): missing clause added; X6/X7 rest on 360 unlogged runs (rse-10) | R4 no direct link; X7 uninformative |
| C15 | 5/5 | 4/4 | 3/5 | 2/3 | A | **B** | cc-02: selection toward typicality, no novelty measure | c: conceded in the claim; "collisions" defined at score level (daw-07); Lattner and Deruty as context | claim-level concession |
| C16 | 4/4 | 3/4 | 2/4 | 2/6 | A | **B** | pl-03: "settable by construction" hides undistinguished levels | c: deterministic mapping only; 6 of 21 PARAM energy and 468 of 899 section ENERGY values at 0.5 or lower give identical drums; articulation unmeasured, Cancino-Chacón et al. 2018 as a direct contrary entry (daw-02) | claim-level concession |
| C17 | 4/5 | 1/3 | 5/7 | 3/3 | B | B | cc-03/daw-03: what section plans state | b: schematic plus arrangement targets; formal function, dramaturgy and automation outside; DEVELOPMENT and VARIATION intents change no notes | R2 conceded |
| C18 | 3/4 | 2/4 | 0/4 | 4/5 | C | C | cc-08: album coherence also rests on thematic and lyrical threads | c: conceded in the claim; Burns 2016 as context | design proposal; R3 no direct link; RQ18 not run |
| C19 | 0/3 | 3/3 | 1/4 | 4/7 | B | B | law-01/law-03: screen uncalibrated; exports carry no AI marks | b: calibration needs a commonness-weighted baseline, adjudicated cases and an operating point; both formats have fields for marks, none written; EU AI Act Art. 50 named as an open question | R1 no direct link; per-revision whole-score records (daw-05, c) |
| C20 | 3/8 | 4/4 | 4/4 | 2/7 | B | B | rse-02/rse-01: cross-toolchain evidence and library reach | a+b: CI and study builds pass the same 21 corpus and 26 humanised hashes; humanisation and contour_wave named; four reproducibility studies counted; artifact gaps, CRLF fixtures and licence classes conceded (rse-03, rse-04, law-08) | one machine; artifact not yet ready for evaluation |

Totals round 2: A 0, B 15, C 5, D 0 (round 1 after the panel: A 3, B 12, C 5, D 0).

Reading the change: the three remaining A grades (C06, C15, C16) fell to B because each now states an unmeasured
weakness of its own mechanism (typicality pressure, undistinguished control levels), not because evidence was lost; no
reason lost a counted link, and five reasons gained one. The wave narrowed wording in 32 places and conceded 14 points;
it rebutted 3 with verified evidence. Grades reflect evidence shape, not the merit of the design.
