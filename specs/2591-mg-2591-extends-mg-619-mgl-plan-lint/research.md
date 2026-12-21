# Research: MG-2591

## R1 Where realised collisions are measured
- Decision: extend the MG-638 register planner (CLI `mgl registers`, MCP `mgl.registers`), which already compiles the
  plan over fixed seeds and measures `arrange::registerCollisions`.
- Rationale: the lint never compiles (MG-619 contract); the planner is the existing realised-collision surface and keeps
  the first seed's composition of the current plan and the chosen layout.
- Alternatives: a new lint rule over compiled notes (rejected: breaks the compile-free lint contract and the pinned
  `lintRules()` list quoted by experiment prompts); a new CLI command (rejected: duplicates the planner).

## R2 Partition definition
- Decision: reuse the planner's collision masks (`buildMasks`, zero shift); a note's section is the section whose tick span
  [barToTick(startBar), barToTick(startBar + bars)) holds the note's start; leftovers go to `outsideSections`.
- Rationale: identical definition to the song total, so the sums are exact (SC-001) by construction.
- Alternatives: count a note in every section it sounds in (rejected: sums would exceed the song total).

## R3 Pair attribution
- Decision: within a section, a pair (a, b) counts notes of a colliding with b plus notes of b colliding with a, both
  starting in the section (same as `PairCollision::total()`), so pair counts per section add up to the song's pair totals.

## R4 Lint purity evidence (AC-4)
- Decision: a new Qt-free program lints every `.mgl` fixture under `tests/fixtures/mgl/lint` plus the register-planner
  fixtures: canonical text before == after, two calls equal, forward and reverse order equal.
- Rationale: MG-619 SC-005 asserts canonical identity inside its rule tests; AC-4 asks for an explicit function-behaviour
  check, including call order independence.

## R5 AC-2
- Decision: cite MG-625 FR-005 and `core.prompt_kit_plan` (repair turn carries "Lint report (MG-619)"). No new test.
