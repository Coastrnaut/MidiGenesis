# Lead composer role (MG-203)

`include/midigenesis/orchestration/lead_composer.h` and `role.h` are part of mg_core (ADR 0003), so there is no Qt and no transport.
The lead composer is the first composer role. It turns a brief into a long-form MGL plan and explicit intent
constraints, and hands the plan to the MG-202 composition state as a proposal.

## Brief

The brief can set genre (an MG-060 profile id or name), mood, tempo (20..300 BPM), key, meter, duration
(2..1200 s), form (section types), energy shape (arch, build, wave, steady, late_climax) and exclusions (track roles).
It can also include optional free text. The free text is compiled locally with the MG-064 prompt compiler and is
never sent to a provider. Text that references an artist or a song ("in the style of", "sounds like", "cover of",
"like the song") is refused with `orch.lead.artist_reference`. This check is a marker list, not a classifier.

## Plan

- **Target bars**: duration x tempo / 60 / quarters per bar, rounded to a multiple of 4.
- **Form**: the requested section types, the provider's validated suggestion, or a default template:
  INTRO, k x (VERSE, CHORUS), BRIDGE, BUILD, CLIMAX, OUTRO. k is the smallest value for which no section exceeds
  32 bars; small pieces use reduced forms. Bars are allotted in 4-bar groups by type weight, and the total equals
  the target exactly. A piece can have at most 64 sections.
- **Narrative roles**: establish, develop, statement, contrast, rise, climax, release and resolve. Each section has
  one narrative sentence.
- **Energy**: piecewise curves for the shape. The climax is the last CLIMAX section, otherwise the last statement;
  late climax puts it at 75% or later and wave puts it on the last high section. The mood mapping scales energy and
  raises tension.
- **Harmony**: original 4- or 8-bar roman-numeral templates per narrative role. Each ends with the cadence its role
  calls for (authentic, half or plagal) and is emitted with MG-152 cadence goals that the MGL validator confirms.
  Modal keys get absolute chord symbols and no goals.
- **Seed theme**: `HOOK`, a deterministic placeholder pattern chosen by the seed. The melody specialist (MG-205)
  writes the real hooks.
- **Ensemble**: the profile's roles minus exclusions. The lead plays the theme in develop, statement and climax
  sections. Other roles use their profile strategies and are muted in sections below their energy threshold.

The plan passes `mgl::validateSemantics` and compiles.

## Constraints

- Explicit brief fields become hard constraints owned by `user`: genre, mood, tempo, key, meter, duration, form,
  energy_shape and exclude_<role>.
- Decisions the lead composer makes become soft constraints owned by `lead_composer`, each with a rationale, plus a
  `narrative` constraint.
- `checkIntent` measures tempo, key, meter, duration (within 5% or one 4-bar group), genre, form (requested types
  in order), the energy-shape predicate and exclusions. It records mood (with its mapping), narrative and other
  kinds without judging them.
- Conflicts between explicit fields, such as a happy mood with an explicit minor key, are listed in the plan notes.
  The explicit value wins.

## Delivery

`briefConstraintRequest` is a constraint update authored by the user. `leadProposal` is a plan revision authored by
`lead_composer` that carries its soft constraints. Both go through MG-202, so they are staged, need user approval,
are lock-checked and are refused if stale.

## Provider policy

The provider is optional. With no provider, the plan is fully offline and deterministic. With one, the lead
composer makes at most one call:

- **Request**: the system prompt plus the symbolic brief JSON. It contains no free text, paths or secrets;
  `promptMinimizationViolation` checks this before sending.
- **Limits**: output tokens are capped at min(budget, 1024), and answers that arrive after the time budget are
  discarded.
- **Validation**: the answer must be strict JSON with known section types, weights 0.5..4, at most 64 entries and
  one narrative sentence of 1..200 bytes per section. An explicit brief form or energy shape always wins.
- **Fallback**: any failure (invalid answer, refusal, over budget, offline provider) gives the offline plan, and the
  reason is recorded.

Provenance labels the source: "offline algorithmic (no model)", "mock provider '...' (protocol test, not a real
model)" or "model '...' via provider '...'".

## Sources

The register holds the sources used here:

- **S043, S044**: algorithmic-composition surveys; the planning layer is framed by the musical function it serves.
- **S017**: formal-function vocabulary (beginning, middle, end); only the vocabulary is borrowed.
- **S062**: tension and narrative arcs, used as a research direction.

The curves, weights, templates and patterns are original.

Tests: `test_orch_lead_composer`, `core.orchestration_standalone`.
