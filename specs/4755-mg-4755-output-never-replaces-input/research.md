# Research: MG-4755

- **Decision**: one shared comparison that also builds the sentence. **Rationale**: twelve commands need the same check; a sentence
  written twelve times drifts. **Alternatives**: a check in the writer itself (it does not know what the command read).
- **Decision**: check before reading. **Rationale**: a refused command then never depends on the content of the files.
- **Decision**: one list in front of the commands of `midigenesis`. **Rationale**: a command added later is one line, and a missing pair
  is seen in one place. **Alternatives**: a check in each command (that is how the gaps arose).
- **Decision**: exit codes of existing refusals stay; their sentences are now the shared one, except for `format`, `transitions`,
  `registers` and `suggest`. **Rationale**: scripts read the code; the start `--out names the input file` stays the same.
- **Decision**: a base project replaced by `--project` is editing in place. **Rationale**: lead, 25 December; the backup keeps it.
- **Decision**: gaps behind an explicit `--overwrite` or `--replace` are reported, not closed. **Rationale**: the person said yes to
  replacing; changing that is a changed public contract.
