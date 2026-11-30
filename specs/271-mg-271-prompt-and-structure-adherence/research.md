# Research: MG-271 Prompt and structure adherence

## Existing code inspected

- `analysis.h` MG-084 `promptAdherence(ai::ConstraintSet, c)`: global tempo, key, meter, duration, genre,
  instrument presence; items `{constraint, requested, actual, hard, satisfied}`; score weights hard 2 / soft 1.
  No sections, no regions. Kept unchanged; its weighting and duration rule are reused for consistency.
- `ai::SongPlan` / `PlanSection {label, type, bars, energy, harmony}` / `TrackPlan {role, ...}`;
  `gen::ComposeRequest {sections (FormSection label/type/bars/energy), key, roles, ...}`; `Composition`
  sections (startBar, bars, energy), `keyChanges`, `motifs`, `Note::motifId`, `Note::id`.
- `estimateKey(c)` (Krumhansl-Schmuckler) for the soft estimated-key item.

## Sources

- **Krumhansl & Kessler 1982**, Psychological Review 89(4) 334-368, DOI 10.1037/0033-295X.89.4.334 (Crossref
  checked 2026-11-30): key profiles underlying the existing estimate. Limitation: profile correlation on a
  short section is unreliable, hence the estimate is a soft item and the declared key the hard one.
- **Temperley 1999**, "What's key for key?", Music Perception 17(1) 65-100, DOI 10.2307/40285812 (Crossref
  checked): known failure modes of the K-S algorithm (modal and short passages); motivates reporting both
  declared and estimated keys rather than failing hard on the estimate.
- Hard vs soft constraints follow the project's MG-084 convention (hard = requirement, soft = preference) and
  the general constraint-programming distinction; no external method is copied.

Register note: sources cited here; adding them to the shared source register is left to the lead's register pass.

## Decisions

- Match sections by order (labels reported, not used for matching): explicit, no hidden re-alignment.
- Relative energy = density / max density; tolerance 0.25 (soft).
- Motif return by tagged notes only; untagged recurrence is already measured by MG-266/267 metrics.
- One item per offending track for exclusions so each mismatch has one track and exact notes.
- Requests are structured; free-text prompts go through the existing compiler (MG-064) first. No prompt
  corpus or evaluation prompt set is read by code, tests or fixtures of this feature.
- Rejected: a single pass/fail per section (loses the region), estimating key shifts as hard (unreliable).

## Worked fixture

Piece (4/4, 120 BPM, C major, no key change): section a = bars 0-3 with Lead quarter notes (4 per bar,
motif m1 tagged in bar 0) and Bass; section b = bars 4-5 (2 bars) with Lead eighth notes (8 per bar) and a Pad
chord in bar 5; one Lead C# planted in bar 2. Request: a {bars 4, energy 0.1, Lead required}, b {bars 4,
energy 1.0, Bass required, Pad excluded, motif m1 returns, key G major}, c {bars 2}; song: Lead required, pitch
class 1 excluded. Relative energies a 0.5, b 1.0. Expected unsatisfied items (region): a energy (soft, bars
0-4), b bars (hard, bars 4-6), b Bass required (hard, bars 4-6), b Pad excluded (hard, Pad track, bars 5-6,
the pad notes), b motif return (soft), b declared key (hard), b estimated key (soft), c missing (hard, bars
8-10), song pitch class 1 (hard, Lead track, bars 2-3, the C#). Hard 6, soft 3. A key request yields two
items by design: the declared key (hard) and the estimate (soft).
