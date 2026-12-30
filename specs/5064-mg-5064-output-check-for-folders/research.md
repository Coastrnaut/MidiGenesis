# Research: MG-5064

## Which commands pass the shared check by?

- **Decision**: `range variants`, `theory fixtures generate`, `theory fixtures write-manifest`.
- **Rationale**: named by the lead from the review of MG-4917. `range variants` asks `keepInputs` since MG-4917, but not the project rule nor the dry run.
- **Alternatives considered**: a search of every direct write in the studio commands. That is MG-4917's own review and is not repeated here.

## May the manifest be renewed in place?

- **Decision**: no, unless its content stays the same.
- **Rationale**: MG-4917's rule has one meaning for all commands. The old Python tool wrote in place; the one caller in the repository
  (`tests/cli/r8_explicit_inputs.cmake`) uses another folder.
- **Alternatives considered**: `--overwrite` as a yes for this one file, as `mgl compile --base X --project X` does with a kept copy.

## How are files replaced?

- **Decision**: every file is written whole beside its name and then gets it: `saveAtomic` for one that was there, `saveNew` for a
  new one, so that a file made meanwhile stays (`studio.output.exists`).
- **Rationale**: MG-4760 FR-001 and FR-002: a file is reported only when it is on the disk, and no cut-off file has a wanted name. The largest set
  has 36,264 files and is made by a developer; it takes some minutes longer.
- **Alternatives considered**: `writeFilesTogether` for the whole set: it prepares all files beside their targets and flushes each.
