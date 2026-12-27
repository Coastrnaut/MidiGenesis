# Research: MG-4462

- **Decision**: ask in `beforeStart`. **Rationale**: it runs after the program check and right before `QProcess::start` (src/qt/claude_cli.cpp:220-227); the Offline
  check (MG-4227) already sits there. **Alternative**: only the gate (misses a hold set during the program check, up to the help read).
- **Decision**: one shared reader for studio and command line. **Rationale**: one way of reading the state and notes (MG-4198 FR-005, FR-010). **Alternative**: a
  second reader in the factory host (could drift).
- **Decision**: the gate's check runs also with `--auto-usage`. **Rationale**: the reading of Claude Code's figures does not see another lane's note. **Alternative**:
  drop the gate's check (the run would start the program check for nothing).
