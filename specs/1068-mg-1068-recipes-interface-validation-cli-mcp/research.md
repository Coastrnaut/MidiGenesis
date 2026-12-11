# Research: Recipes interface, validation, CLI and MCP tools (MG-1068)

## R1 Recipe = curated ComposeRequest over existing strategies
- **Decision**: a recipe compiles to one `ComposeRequest` with explicit `roleSpecs`; the base preset supplies only the
  harmonic grammar, bars per chord, groove and humanization.
- **Rationale**: master plan section 304 asks for a thin adapter over the existing registry and song engine, no new
  registry; R8F19 "curate small genre/use-case recipes over existing stable strategies".
- **Alternatives**: a new pipeline/runner (rejected: duplicate engine); MGL text recipes (rejected: MGL is the song
  plan language, a recipe is a catalog item; heavier validation).

## R2 Ranges reach the engines
- **Decision**: `RoleSpec.low/high` (opt-in) replace the instrument-and-lane range for that role; validation requires
  the declared range inside instrument range and arrangement lane, at least 12 semitones; after `orchestrate` (whose
  clash step may move a note an octave inside the lane) notes outside the declared range are folded back by octaves and
  counted.
- **Rationale**: the song engine computes ranges internally (song.cpp lines 234-236) and has no input for them.
- **Alternatives**: clamp after compose only (rejected: hides engine behaviour); widen lanes (rejected: changes every
  existing song).

## R3 Byte identity of existing paths
- **Decision**: every new field defaults to the old behaviour; the new code runs only when `roleSpecs` is non-empty.
  Proof: existing fingerprint tests (`core.generator_pipeline`, catalog and preset goldens, song tests) unchanged.

## R4 Five first-sketch recipes
- **Decision**: pop, rock, lo-fi, R&B, trap (the MIDI-for-Ableton genre briefs, master plan section 1060), strategies
  and instruments copied from the existing MG-635 presets, ranges = instrument range intersected with lane, minus a
  little headroom; forms 24-32 bars; tempo ranges within the preset range.
- **Rationale**: pop-first slice and "first audible coordinated sketch without key/account"; no new algorithms.
  No listening claim; MG-1069 adds lifecycle and evidence grades.

## R5 Document format
- **Decision**: JSON `mg.recipe/1`, closed members, strict parse (duplicate keys refused through the core JSON reader),
  256 KiB bound; key as `{"tonic": 0..11, "scale": name}`; meter as `"N/D"`; params as an object of numbers.
- **Alternatives**: tonic as a name (rejected: two spellings for one value break round-trip identity).

## R6 Error codes
- **Decision**: domain codes `recipe.*` (like `song.*`, `registry.*`), not added to the MG-1023 helper registry, which
  covers helper failures only (io/json/proc/id). CLI exit codes from `core/exit_codes.h` (composition failure uses 6,
  the canonical "export"/"generation" row).

## R7 MCP tools
- **Decision**: three read-only tools under `catalog.read`, names `recipe.list`, `recipe.describe`,
  `recipe.validate`; the validate input is the recipe object itself under `recipe` with a closed schema mirroring
  `mg.recipe/1` (bounded strings and arrays: at most 12 roles, 32 params per role). No compose tool: composing goes
  through existing candidate tools or the CLI; this keeps the MCP surface read-only and bounded.
- **Name check**: no forbidden token in names or capabilities (`containsForbiddenToken`).

## R8 Independent oracle
- **Decision**: `mg_oracle_recipe` built with `mg_add_oracle_target` from the oracle SMF reader (`smf.cpp`) and JSON
  reader (`metric_family/json.cpp`); expectations hand-written from the spec's recipe table.
- **Rationale**: constitution IV and the master plan's "independent reader and actual-note checks on music output".
