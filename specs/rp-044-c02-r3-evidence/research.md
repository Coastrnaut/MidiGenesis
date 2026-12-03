# Research: Evidence C02-R3

## R1. Cached copies

- **Decision**: Use `docs/pdf/vankranenburg2020-ismir-boundary.pdf` (sha256 prefix 3dfd0edd),
  `sears2017-jnmr-cadence-am.pdf` (f7351284) and `sears2014-perceiving-cadence-mcgill.pdf` (47e3c6b1). All were present
  on 2026-12-03 and match the scout records; full hashes are re-checked at implementation.
- **Rationale**: Brief cache location.

## R2. Lawful access

- **Decision**: ISMIR proceedings (Zenodo) are open access. The two Sears copies are accepted manuscripts in the McGill
  institutional repository (scholaris). They are accepted if the repository record shows public access. The author
  manuscript is recorded as `version: accepted manuscript` and the locators are mapped to it.
- **Rationale**: Open access only; an author copy is allowed by the worker brief.
- **Alternatives considered**: Publisher versions (T&F, UC Press) are paywalled and not used.

## R3. Directness and clause scope

- **Decision**: van Kranenburg 2020 and Sears 2018 are corpus studies of symbolic melodies or scores: direct for clause
  a. Sears 2014 is a perception study: indirect, clause a only. None bears on clauses b or c.
- **Rationale**: Spec clarification; the "because" test for clause a is "boundaries are marked by cadence and long
  notes, because corpora show long notes and predictable cadential events at phrase ends, and listeners hear such
  cadences as endings".
- **Alternatives considered**: Treating these as support for the whole reason. Rejected because it would overstate
  the generator clauses.

## R4. Transfer limits

- **Decision**: Each link's `limitations` names its corpus. van Kranenburg: Dutch and German folk songs and Bach
  chorale soprano lines. Sears 2018: Haydn quartet expositions. Sears 2014: Classical excerpts, with musician and
  non-musician listeners. Each also states that it is not pop song generation.
- **Rationale**: Representativeness: evidence names its source and method.

## R5. Note content

- **Decision**: Four sentences:
  1. Clause a: Dai 2020 on POP909, plus the independent corpora as provisional support.
  2. Clause b: Dai, Yu and Dannenberg 2022.
  3. Clause c: Naruse et al. 2022 alone.
  4. Concessions: one generator study, a listener gap, the pasting caveat, and harmony-frame causation untested.

## Round 5 results (review-round5-C02, 2026-12-03)

- Clause (c) corrected: Naruse measured listener-located boundaries and rated closure (3.00-3.28 of 4 vs 1.29 for cut-off pieces), no tonic or note lengths; revised_text, argument_note, entailment, R3-F3 and must_answer updated. Counts: R3 5 counted, 4 direct (Naruse direct per review-round5).
