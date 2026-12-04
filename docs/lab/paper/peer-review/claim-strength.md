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

## After the panel

Filled in task T021 after verification and integration.
