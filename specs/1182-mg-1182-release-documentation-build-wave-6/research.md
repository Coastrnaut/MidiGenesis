# Research: MG-1182

## R1. One command, one more step

- **Decision**: `docs.py release` rather than a second script.
- **Rationale**: CLAUDE.md names one local docs command; the release build differs only in settings and checks.

## R2. Allowlist before build

- **Decision**: all allowlist and blocked-path checks run on the sources before any output is written.
- **Rationale**: a private path must never reach the build folder, even briefly (AC-024).
- **Alternatives**: scanning the built HTML (kept as a second pass over the output; the source pass decides).

## R3. Reproducible output

- **Decision**: the build date is the release commit's time; file order is sorted; no random ids.
- **Rationale**: two builds of one commit must be byte-identical (FR-008).

## R4. PDF builder

- **Decision**: chosen and pinned when MG-1172's lock is made; a builder that needs no separately installed LaTeX is
  preferred, so the lock stays the only install.
- **Rationale**: no automatic downloads; one locked environment.

## R5. Final audit proof without running product tools

- **Decision**: read the signed release audit file and the release record line naming the gate where
  `governance.wave_loss_audit` passed.
- **Rationale**: the docs environment never runs CTest or product tools (CLAUDE.md).
