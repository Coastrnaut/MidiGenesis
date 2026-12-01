# Research: MG-472 Agent findings view

Sources: S850 (new, Google PAIR People + AI Guidebook, Explainability + Trust), S851 (new, Visual Studio Code docs,
Errors & warnings), S744 (registered, Fowler: Event Sourcing, for "stored records only"), S310 (registered, Amershi et
al. guidelines).

## Decision: severity only as recorded, shown as categorical words with fixed cut-offs
- Rationale: S850 recommends categorical confidence displays only with defined cut-offs and warns that confidence can
  mislead. Levels high (>= 0.67), medium (>= 0.34) and low are derived only from a stored 0..1 severity; records without
  one say "severity not recorded" instead of an estimate.
- Alternatives: derive severity from deviation (rejected: a new judgement not in the record); colour-only badges
  (rejected: WCAG non-colour cue; words are always present).

## Decision: every finding is a jump target
- Rationale: S851 describes problems listed in one panel with keyboard navigation between them and inline markers at
  their location. Each finding carries a target (track, bars, ticks, sections, present notes) and the panel emits it on
  Enter or double-click.
- Alternatives: text locations only (rejected: acceptance asks for direct navigation).

## Decision: persist the critic report as an append-only record
- Rationale: severity, measured values and cited notes of MG-216 findings exist only in memory today; recording them
  as a content-addressed blob plus event keeps them across restart without recomputing (S744: state from stored events).
- Alternatives: recompute on view (rejected: the song may have changed; "no recomputed imaginary history"); a new table
  (rejected: needs a migration for append-only data).

## Decision: caveats from the metric registry
- Rationale: the registry already documents direction ("never better"), kind, advisory range and unknown conditions;
  the view shows them with the measurement basis rather than writing new prose.
