# Research: MG-3915

- **Decision**: read support from `claude --help`. **Rationale**: it is a local listing, sends no prompt, and the flag
  table (`checkCliHelp`, MG-1205) already reads it. **Alternatives**: assume support from the version number (rejected:
  silent if a version drops the flag); always pass `--effort` (rejected: an unknown option fails the call after start).
- **Decision**: levels are the first parenthesised list on the `--effort` line or the next. **Rationale**: Claude Code
  2.1.355 prints "--effort <level>   Effort level for the current session" and then "(low, medium, high, xhigh, max)".
- **Decision**: one refusal code with a reason. **Rationale**: Music handles all three the same way (fix the arm or the
  CLI); the reason is in the message.
- **Decision**: reserve `CLAUDE_CODE_EFFORT_LEVEL`. **Rationale**: the effort reaches the program only on the command
  line, so the record and the argv hash describe it completely. The parent allow-list already drops it.
