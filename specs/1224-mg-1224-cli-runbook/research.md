# Research: MG-1224

- **Decision**: check in CMake script mode. **Rationale**: tooling is C++/CMake (CLAUDE.md); a cmake -P check needs no new
  binary. **Alternatives**: an mg_repo_check subcommand (rejected: it cannot run the built tools, repo_check starts no
  program); Python (forbidden).
- **Decision**: match options against the command's own usage line in `mg_evidence --help`. **Rationale**: the help
  contract (MG-1023) prints `  <name> <usage>` per command; this catches an option on the wrong command.
- **Decision**: longest command-name prefix. **Rationale**: names have one or two words (`build check`, `lane-switch
  announce`).
- **Decision**: mg_repo_check subcommands from the `subcommands:` line of `--help`, options from `--help`.
  **Rationale**: its options are global; `list` summaries contain `;` and `[`, which break CMake list handling.
