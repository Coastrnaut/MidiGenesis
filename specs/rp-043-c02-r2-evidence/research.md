# Research: Evidence C02-R2

## R1. Cached copies

- **Decision**: Use `docs/pdf/arxiv-2611.01047.pdf` (sha256 prefix cf77aef4) and `docs/pdf/collins2016-aiedam-style.pdf`
  (467623eb). Both were present on 2026-12-03 and match the scout records; the full hashes are re-checked at
  implementation.
- **Rationale**: These are the brief's cache locations, and using them avoids refetching.
- **Alternatives considered**: The worktree `out/paper-cache` holds identical copies. It is not used.

## R2. Lawful access to the Collins AIEDAM article

- **Decision**: Accept the copy only if the Cambridge Core URL serves it as open access (gold OA or an OA licence
  shown on the article page or in Crossref `license`). Otherwise drop the candidate and log the reason.
- **Rationale**: Open access only; no paywall bypass.
- **Alternatives considered**: An author repository copy (for example an institutional accepted manuscript) would be
  acceptable if found via OpenAlex `best_oa_location`.

## R3. Placement and directness

- **Decision**: The similarity-label preprint goes to `links`, provisionally direct: an explicit theme given to a
  symbolic generator, with measured similarity control. The Collins study goes to `contrary` with a `bearing`.
- **Rationale**: Spec clarifications. The Collins finding is a null result on rated stylistic success for inherited
  repetition patterns.
- **Alternatives considered**: Treating Collins as a link for "measurable", since the pattern was imposed and
  verified. Rejected because its tested outcome is perceived style, and the result is null.

## R4. Note content

- **Decision**: Keep the reviewer-approved structure: Theme Transformer, MorpheuS and Yin-Yang carry the
  recurrence and development evidence, and Yin-Yang carries the named-operations contrast. Add the preprint only as
  provisional support for "controllable", with its small effect. Concede the looping inflation (MT SD 0.67 > YY 0.63;
  POP909_lm 100% label repetition) and the Collins null result.
- **Rationale**: At most 4 sentences; counted links first.

## Round 5 results (review-round5-C02, 2026-12-03)

- Zhou et al. condition-adherence ratings stated on a 10-point scale; review_response added. Counts unchanged: R2 3 counted, 3 direct.
