# Research: MG-4574

- **Decision**: build the planned command line with the send's own builder (`buildCliArgs`, mg_core). **Rationale**: one builder, so equal inputs give equal bytes.
  **Alternative**: hash the arm's fields (would not catch a builder change).
- **Decision**: compare in `beforeStart`. **Rationale**: it already runs right before the start and receives the arguments (src/qt/claude_cli.cpp:220-227).
  **Alternative**: compare in the runner before the send (the program check after it can still change the flags, MG-4116).
- **Decision**: assume the arm's named flags are supported at plan time. **Rationale**: the plan starts no program; a program without the flag is refused at
  send time anyway (MG-3915) or now by the hash. **Alternative**: read the help at plan time (starts a program before consent).
- **Decision**: same bytes as the recorded `argv_sha256`. **Rationale**: the record and the plan can be compared by eye and by tool.
