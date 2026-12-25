# Research: MG-4755

- **Decision**: one shared comparison that also builds the sentence. **Rationale**: twelve commands need the same check; a sentence
  written twelve times drifts. **Alternatives**: a check in the writer itself (it does not know what the command read).
- **Decision**: check before reading. **Rationale**: a refused command then never depends on the content of the files.
- **Decision**: keep existing refusals and their wording. **Rationale**: scripts and tests read them.
- **Decision**: gaps behind an explicit `--overwrite` or `--replace` are reported, not closed. **Rationale**: the person said yes to
  replacing; changing that is a changed public contract.
