# Research: MG-4754

- **Decision**: put replaced files back instead of only reporting them. **Rationale**: port files belong together, and MG-4759 needs
  the same for plan and project. **Alternatives**: write in order and list the written ones (leaves a broken set).
- **Decision**: copy the earlier file aside, then replace it in one step. **Rationale**: the name always holds a whole file, also when
  the program is killed. **Alternatives**: rename the earlier file away first, as the A/B render does (the name is empty for a moment).
- **Decision**: older port files are replaced and named on the command line. **Rationale**: docs/cli/README.md, "Existing files", and
  scripts that repeat an export. **Alternatives**: refuse without a new option (breaks those scripts).
- **Decision**: reuse `isSameFile`. **Rationale**: it already asks the file system for identity, so hard links, symbolic links, short
  names and letter case are covered for files that exist; for names that do not exist yet it compares full names by the disk's case rule.
