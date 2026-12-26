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

- **Decision**: an existing file with other content atomically, a new file as today.
- **Rationale**: only an existing file can be lost. A flush for each of 36,264 new files would cost minutes.
- **Alternatives considered**: `writeFilesTogether` for the whole set: it prepares all files beside their targets and flushes each.
