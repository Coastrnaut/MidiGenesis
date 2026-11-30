# Research: MG-157 MGL compiler

## R-157-1 Compile target: existing score, not a new IR
- **Decision**: compile straight into `mg::Composition` (via the MG-154 skeleton and MG-152 chord events); the source map
  stores only stable ids, JSON-pointer paths and text locations.
- **Rationale**: MGL contract §1 makes `mg::Composition` the only score of record; a parallel note IR would duplicate the data
  model the acceptance forbids. Source maps that point from output to source positions are the standard compiler
  technique (e.g. the Source Map v3 format used by JavaScript toolchains) and need no copy of the output.
- **Alternatives**: an intermediate MGL "rendered plan" with notes (rejected: duplicate score model).

## R-157-2 Using `ComposeRequest`
- **Decision**: provide a lossy projection to `gen::ComposeRequest` but generate with per-cell registry calls.
- **Rationale**: `ComposeRequest` has one strategy per role, a preset form and song-engine passes (theme recurrence,
  orchestration, humanize) that MGL plans state explicitly instead; per-cell calls realize overrides, registers and params.
  The projection keeps existing tools (batch/bundle reproducibility) usable and reports every loss.

## R-157-3 Determinism
- **Decision**: named substreams per cell (`mgl/<track>/<section>`), id allocation after sorting, metadata without build
  version or time, canonical MIDI = `writeSmf(compositionToSmf(c))`.
- **Rationale**: `RandomStream::substream` (MG-019) is independent of draw order, so adding a track does not perturb others;
  the existing song engine uses the same pattern.

## R-157-4 Locks on recompile
- **Decision**: const base; locked tracks copied, locked notes retained, locked chords/sections must be reproduced, else typed
  refusal; nothing partial.
- **Rationale**: Project hard rule (locks, transactional changes); mirrors `applyHarmony` and `applyPatches` (MG-152/155).

Sources: MGL AST contract (specs/147-…/contracts/mgl-ast-v1.md), MG-154/155 contracts, Source Map Revision 3 proposal
(public specification, used only as the conceptual pattern). Provenance: standard compiler techniques; no novel
technique claimed; no external code or data copied.
