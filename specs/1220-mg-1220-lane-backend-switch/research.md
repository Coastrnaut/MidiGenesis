# Research: MG-1220

- **Decision**: the step writes files and never launches the rerun. **Rationale**: keeps it offline and testable;
  launch belongs to the lane driver under its protocol and GO. **Alternatives**: launching `mg_real_run` (rejected: needs
  MG-1215 and a real CLI, forbidden in tests).
- **Decision**: lane log lines are plain `word key=value` text. **Rationale**: lane drivers are shell scripts that
  already append such lines (docs/lab/engineering/runs/o-run.sh); a reader needs no JSON tooling.
- **Decision**: "in advance" = the protocol's sha256 logged in the lane log before the refusal line. **Rationale**: the
  log is append-only, so line order proves the protocol was fixed before the refusal (research v2 §5 "announced before
  the first CLI cell"). **Alternatives**: file timestamps (rejected: not reliable across copies).
- **Decision**: weekly limits `now - start >= 5` or `now >= 85` stop. **Rationale**: owner Q3 and v2 §5.
- **Decision**: refusal codes under `lane_switch.*`, exit 7 (kExitPolicy-style refusal, as MG-1221 uses 7 for
  backend_fields). **Rationale**: one exit for "refused by rule".
