# Research: MG-5008

## Refuse or offer a practice run in `mgl compile` and `mgl format`

- **Decision**: refuse.
- **Rationale**: neither ever named one; a refusal can't be read as "it would work". `mgl validate` already answers whether a plan compiles.
- **Alternatives considered**: a real practice run. It would need its own output and tests, and nobody asked for it.

## Where the options of a command are listed

- **Decision**: one table with the function beside the options.
- **Rationale**: eleven commands shared one list of 17 options and 7 flags; that is why eight options without effect passed. A new command can't join without its own list.
- **Alternatives considered**: a check inside each command, which can be forgotten.

## The plan that `factory run --dry-run` writes

- **Decision**: it stays, and the help names it.
- **Rationale**: the person approves the fingerprint of exactly that file. `interleave --dry-run` is the only way to get the plan of an interleaved batch.
- **Alternatives considered**: write nothing. Then `interleave` would need a new `plan` command, and every written workflow of the factory changes.

## Which studio commands wrote in a practice run

Every direct write in `src/cli/studio/` was read. Six had no guard: `listen packet`, `listen unblind`, `metrics card --all --markdown`, `range variants`, `stats validate`, `proof-d record` (its folder).
`audibility`, `theory fixtures`, `album export` and the shared writer had one. The test holds the list of these sources, so a new one fails it.
