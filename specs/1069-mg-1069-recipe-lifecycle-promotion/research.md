# Research: Recipe lifecycle and promotion (MG-1069)

## R1 Where lifecycle state lives
- **Decision**: one table document (`mg.recipe.lifecycle/1`) at a path the caller names; no table ships.
- **Rationale**: FR-001 separates lifecycle from recipe documents; a shipped table would carry decisions without
  evidence in this repository (Assumptions: real promotions are a reviewer's act with real evidence).
- **Alternatives**: status members inside `mg.recipe/1` (rejected: spec and plan scope "separate lifecycle table");
  a built-in table in code (rejected: promotion would need a code change and a build).

## R2 Who writes
- **Decision**: only `mg_evidence kit recipe-decide` and `kit recipe-callers` write; the product's `recipes status`
  reads.
- **Rationale**: plan scope "promotion writes through the kit"; the kit already owns run-folder integrity (MG-1044
  `readIndex`, `escapesRoot`, attempts ledger) and the no-overwrite and atomic-save rules (MG-1042).
- **Alternatives**: a product `recipes promote` (rejected: second copy of the integrity rules); an MCP write tool
  (rejected: MCP tools are proposal-only and this is not a musical proposal).

## R3 Evidence summary seam
- **Decision**: the kit command reads files and produces an evidence summary (per song: manifest fields, MIDI sha256,
  per-track note counts and min/max pitch, track names; per run: listing sha256, index sha256, attempts complete);
  the core library decides from that summary only.
- **Rationale**: mg_core has no file I/O for this; the rules become unit-testable with planted summaries.

## R4 Technical checks
- **Decision**: MIDI re-read with the core SMF reader (`midi::readSmf`), notes grouped by track name; a role passes
  when its track exists with at least one note and every note of a pitched role is inside the recipe's declared range.
  The manifest's recipe id/version/seed and `midi.sha256` must match the indexed file.
- **Rationale**: the same properties MG-1068's oracle checks, recomputed from the evidence files, so a decision never
  trusts a manifest's own claims.

## R5 Staleness inputs
- **Decision**: recipe document sha256 = sha256 of the canonical `recipeToJson(recipe).dump()` bytes; per-role
  `strategy@version` from the registry. The generator build version is recorded, not compared (Clarifications Q1).
- **Rationale**: a strategy version bump is the registry's own signal of changed behaviour; the build version
  changes on every unrelated commit.

## R6 Pairs
- **Decision**: pairing key = seed; both sides need an equal tempo in their manifests (the title does not change the music and is not in the compose manifest); sides are identified by
  (recipe id, version) given as `--pair-with ID@VERSION`.
- **Rationale**: KIT-06 asks for same dev set, seed and version comparisons; compose input other than recipe, seed,
  tempo and title does not exist (MG-1068 clarification).

## R7 Determinism
- **Decision**: canonical JSON (sorted keys, 2-space indent, LF) for every written document; the date and reviewer
  are arguments; no paths of the machine are written (run folder named by its listing sha256, files by relative path).

## R8 Exit codes
- **Decision**: kit mapping: usage 2, I/O 3, parse 4, refusal/validation 5, path escape 7 (MG-1044); the product
  `recipes status` uses the MG-1023 table (2/3/4/5).
