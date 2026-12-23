# Research: MG-1410

## R1 Identity proof without compiling
- Decision: compare canonical text (formatText of the parsed plan and of fromJson(migrated)) and JSON equality.
- Rationale: the patch fixture only patches a base composition; compiling it alone is not meaningful. Canonical text
  is the MG-156 identity contract (parseText(formatText(d)) is the same AST).
- Alternatives: compile against tests/fixtures/mgl/patch/base_composition.json (more set-up, same proof).

## R2 Synthetic version 2
- Decision: a registry with the builtin 0->1 step plus a step 1->2 that copies the document and sets mgl_version 2;
  migrateJson(..., target 2).
- Rationale: migrateJson already takes a registry and a target; no product change needed.

## R3 Planted faults
- Decision: (a) a 1->2 step that removes the first note op: the note comparison must report a difference;
  (b) a stand-in version check that maps 2 to 1: the refusal check must report it accepted.
- Rationale: proves the comparisons can fail.

## R4 Refusal wording
- Existing messages (unchanged): parser "unsupported MGL version 2; this build supports MGL 1"; JSON loader
  "...; this build supports version 1"; migrate "the document is MGL N but this build supports up to MGL M".
