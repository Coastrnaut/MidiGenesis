# Research: MG-1223

- **Decision**: substring rules per line, not a parser. **Rationale**: repo_check checks are text checks; the CLI
  backend's safety shapes (group A on feat/mg-1205-1209-cli-adapter: `v.find("--bare")`, a `{"--bare",
  CliFlagClass::Forbidden, ...}` table entry, a name list in `isApiKeyVariable`) carry no argument-building or value-read
  call, so a same-line pairing rule separates them from real misuse. **Alternatives**: an allow-list file of exact lines
  (rejected: brittle across merges); a C++ tokenizer (rejected: size).
- **Decision**: scope by file name. **Rationale**: group A/B/C name their CLI files `claude_cli*`, `cli_bridge/*`; the
  lane switch is `lane_switch*`. Avoids scanning the API key ring, which reads keys by design.
- **Decision**: plain substring search (no regex). **Rationale**: CLAUDE.md asks that documented checks need no regex
  knowledge; the rules are lists of fixed strings.
