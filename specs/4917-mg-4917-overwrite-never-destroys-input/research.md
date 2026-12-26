# Research: MG-4917

- **Decision**: one check in the shared writer, over all options. **Rationale**: a new command is covered without its own list. **Alternatives**: a list of input options per
  command; it is forgotten in the next command.
- **Decision**: an option counts when its text names an existing file. **Rationale**: titles and prompts name none. **Consequence**: an option that happens to have the text of
  an existing file is taken for an input; the refusal loses nothing.
- **Decision**: exit 2, before the "exists" refusal. **Rationale**: MG-4755 uses 2 for the same fault, and the advice "pass --overwrite" would be wrong here.
- **Decision**: compare contents in the three commands with fixed names. **Rationale**: a repeated run with the same result stays possible without the flag, and no note of
  a person is lost. **Alternatives**: a marker file; one more file to keep, and older folders have none.
- **Decision**: `plan.json` and `jobs.tsv` are recognised by their schema and head line. **Rationale**: they change with every permit, so their bytes cannot be compared.
  **Consequence**: a person's edit inside a genuine plan is replaced by the next plan.
