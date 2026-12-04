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
