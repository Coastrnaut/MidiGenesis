# Research: MG-897 E44 engine-family factor

## D1 Where the family is applied

- Decision: in the MGL compiler's ENGINE cell branch, before the engine runs, through `CompileOptions.engineFamily`.
- Rationale: it is the single place where a cell's engine is resolved; THEME/PHRASE cells take another branch, so the
  scope rule (FR-002) holds by construction; the MG-636 per-section fallback already wraps the run.
- Alternatives: rewriting the MGL text (changes the plan and its hash, breaks provenance); a registry override
  (global, would touch every caller).

## D2 Family rule source

- Decision: `gen::familyEngine(registry, family, role, declared)` beside `fallbackChain`; primary/alternate =
  chain[0]/chain[1]; contrast = ascending-id scan of enabled engines registered for the role, skipping chain[0],
  chain[1] and the declared engine; returns no pick when the pick equals the declared engine or none exists.
- Rationale: the contract's rule over registry facts; the derived table is recomputed by `core.r6_engine_family` (T1).
- Alternatives: a hand table (rejected by research: a table can encode a look at output).

## D3 Parameters of a substitute

- Decision: keep the cell parameters the substitute declares, clamped to range; keep `density_mode`; drop the rest.
- Rationale: identical to the MG-636 fallback handling, so a substitute never receives an unknown parameter.

## D4 Default byte-identity

- Decision: `declared` returns no pick and skips every new branch; the CLI adds the result block only when the option
  is present; pinned pre-feature hashes (seed 20261203, theme_lead.mgl) in `cli.r6_engine_family`.
- Rationale: FR-006; a song without ENERGY so MG-894 does not move the pins.

## D5 CLI surface

- Decision: `--engine-family` on `studio validity matrix` (MGL `--input` only; refused otherwise) and `studio
  reproduce`; diagnostic `studio.usage.engine_family`, exit 2.
- Rationale: matrix is E44's realisation source; reproduce gives a one-song SMF hash check and replays a family.

## D6 E44 design

- Decision: loop songs x seeds x families in contract order; rows carry family and counts; `secondary.families` holds
  planned/expected/observed rows, clusters and per-family coverage; the bounded dry run plants development songs under
  the R6-004 names.
- Rationale: FR-010, FR-013.
