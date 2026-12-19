# Research: instrument range bounds and role mapping

## R1. Scope of readers
- Decision: only the CHART range check (target check/score faults and gate) and the new `target lanes` take the new
  bounds. The catalogue in src/theory stays the writing-range source for generation, lint, voice leading and the
  analyze/evaluate gate.
- Rationale: decision 302 is about the CHART's range gate (research §18.4); the catalogue ranges are targets for writing
  parts, and widening them would move generated music and many goldens with no owner decision.
- Alternatives: widening the shared catalogue (rejected: changes generation); a rules-file range table (rejected: the
  bounds are instrument facts, not genre statistics, and would have to be re-locked per genre).

## R2. Program over role word (P3)
- Decision: family from the program after the rules-lane program override; the role word (track role or rules lane
  role) is reported and compared.
- Rationale: the C0 report shows margins of 43-60 st under role-word bounds; MIDI import sets the role from coarse
  program bands, and rules or marks can set a wrong word.

## R3. Sources
- Decision: one cited source per row of the spec's table (Adler 2016 for orchestral instruments; manufacturer
  specifications for 5-string bass, 7-string and 24/27-fret guitar; 88-key compass for keyboards).
- Rationale: AC-1.

## R4. Tunings
- Decision: the range check ignores MG-3538 tunings: bass 23 and guitar 35 are below every drop tuning's lowest
  string (drop C bass 24, guitar 36).

## R5. Census
- Decision: `target lanes --json` gives per-lane rows; the census is aggregated outside the repo as counts only
  (family x role word x agreement, lanes with margin > 12 and their diagnostics).
