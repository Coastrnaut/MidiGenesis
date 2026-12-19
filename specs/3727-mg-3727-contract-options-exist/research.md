# Research: MG-3727

- **R1 Where the check lives.** Decision: an mg_evidence command reading `builtinCommands()`. Rationale: the parser's
  own table is the truth, no copy can drift. Alternative: a repo_check check with a copied table: rejected (drift).
- **R2 midigenesis.** Out of scope: its tables are in the CLI program (src/cli/main.cpp and per-command parsers), which
  mg_evidence cannot link. A follow-up id may expose them through `midigenesis` itself.
- **R3 Frozen folders.** Gated spec folders are never edited (CLAUDE.md); their drift is listed with a reason, so it stays
  visible and the list only shrinks.
- **R4 What counts as usage.** Only fenced code blocks: prose and tables mention options in passing and historical text.
