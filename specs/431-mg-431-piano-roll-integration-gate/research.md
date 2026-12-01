# Research: MG-431 Piano roll integration gate

- **Decision**: Real workspace files (temporary directory) instead of a mock store. **Rationale**: "exact revision
  history" and recovery must be shown on the durable path (MG-327, MG-338). **Alternatives**: legacy undo stack only.
- **Decision**: Keyboard-only script uses the shipped shortcuts of MG-416..MG-430. **Rationale**: proves access
  without a separate accessibility layer. **Alternatives**: calling gesture APIs directly (bypasses input handling).
- **Decision**: Native capture through an environment-gated slot of the same test. **Rationale**: one code path for
  CTest and evidence; CTest never writes files. No new research sources (integration of existing decisions).
