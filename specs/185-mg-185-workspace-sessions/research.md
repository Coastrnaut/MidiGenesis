# Research: MG-185 Workspace sessions

Sources: MG-182 record `docs/mcp/protocol.md` (P3, P6 accessed 2026-11-30) and register entry S076 (MCP security best
practices, accessed 2026-11-30 by MG-140).

## D1 Opaque handles instead of paths
- **Decision**: sessions, projects and candidates are 128-bit random hex handles with prefixes; tools accept only these.
- **Rationale**: P6 "Stateful Tools": state across calls through explicit handles, opaque, high entropy, bounded lifetime;
  S076: state handles are not authentication and should be random. Paths in arguments would be the classic traversal vector
  (threat T04).
- **Alternatives**: relative path arguments with server-side canonicalization (larger attack surface, leaks layout to the model).

## D2 Per-session id minting
- **Decision**: ids are minted per session; the same file gets different ids in different sessions.
- **Rationale**: makes cross-session access impossible by construction (lookup is per session), not by policy check.

## D3 Containment
- **Decision**: roots canonicalized at start; listing skips links; every file's canonical path must remain within its root
  (component-wise, case-insensitive on Windows); re-checked at open time.
- **Rationale**: junctions/symlinks and TOCTOU replacement are the remaining escape routes once paths are not accepted.

## D4 Candidates
- **Decision**: in-memory only, produced by `mgl::applyTransaction` on a copy; base revision is the transaction's own optimistic
  check; locks enforced there.
- **Rationale**: reuse of the existing transactional API (MG-159) rather than new mutation paths; no disk writes until an
  approval flow exists (MG-194).

## D5 Random source
- **Decision**: `std::random_device` (MSVC implementation uses the OS cryptographic generator).
- **Alternatives**: seeded PRNG (predictable handles — rejected).
