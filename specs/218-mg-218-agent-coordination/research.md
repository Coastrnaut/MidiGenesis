# Research: MG-218 Agent coordination

## Decision 1: The five new profiles are backed by existing role functions

- **Decision**: `harmonic_analyst` = MG-204 `reviewHarmony` + MG-206 `reviewHarmonyPlan`; `rhythmic_analyst` =
  MG-207 `reviewRhythm` + MG-209 `analysePercussion`; `mix_texture_reviewer` = MG-211 `analyseOrchestration` + MG-208
  `analyseBass`; `reviewer` = the deterministic merge over all session proposals; `coordinator` = the sequencing,
  budgets and run log. All five propose nothing themselves.
- **Rationale**: the scope requires "meaningful" profiles; reusing measured reviews guarantees every profile is real
  and testable, without a new analysis that would need its own validation.
- **Alternatives**: new analysis algorithms (unvalidated, larger scope); provider-only roles (not offline).

## Decision 2: Footprints from a dry run and an MGL diff

- **Decision**: footprint = cells (track, bar) of every added/removed/modified note, whole-track marks for track
  property changes, chord bars, plan pointers of a transaction; whole score for plan revisions and reverts.
- **Rationale**: transactions name tracks and bars only indirectly (sections, MGL bars, chord lists); a diff of the
  real result is exact and independent of the op kind.
- **Alternatives**: footprints from transaction ops (misses side effects of regeneration and engine restore).

## Decision 3: First wins, then re-staging on approval

- **Decision**: earlier in the stage order wins; after an approval, non-overlapping stale proposals are re-staged as
  new pending changes (same ops, new base); overlapping ones are withdrawn.
- **Rationale**: MG-202 refuses stale approvals by design; re-staging keeps approval per change while letting the user
  approve several independent proposals of one session.
- **Alternatives**: merging transactions into one (hides individual approval); staging only one at a time (slow).

## Decision 4: Sequential default, bounded parallel analysis offline

- **Decision**: parallel workers 1..4 for analysis roles only, offline, joined in configuration order.
- **Rationale**: analysis roles read an immutable snapshot and share nothing; the result is order-independent once
  joined. Provider calls stay sequential, mirroring the tool-use policy of disabling parallel tool use (S069).
- **Alternatives**: parallel provider calls (budget races, non-deterministic logs).

## Sources

- S069 (Anthropic tool use; parallel tool use disabled initially) per the register map for MG-218. No other external
  source is needed: coordination rules are internal policy.
