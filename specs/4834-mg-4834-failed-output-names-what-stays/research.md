# Research: A failed output names what stays

## Check the places first

- **Decision**: use the check that MG-4363 and MG-4811 made, which also tries whether a file can be made at the place.
- **Rationale**: almost all failures are found before a song is stored or a provider is paid.
- **Alternatives considered**: writing the files to a temporary place first; it doesn't cover the final step and needs more disk space.

## Files already written

- **Decision**: leave them and name them.
- **Rationale**: a replaced file can't be brought back, and a written file is right by itself.
- **Alternatives considered**: keeping copies of the older files to put them back; a second failure while putting them back would need the same message again.

## Writing the files later

- **Decision**: point to the same command with `--resume`.
- **Rationale**: from the generate step on, it reads the stored song and asks no provider.
- **Alternatives considered**: pointing to `studio export`; it doesn't write the plan file.

## Two existing tests

Two tests of earlier features used an existing output file to make a command fail after the provider's answer. That is now refused first. They give both files the same name instead, which fails at the same step with the same code.
