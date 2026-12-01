# Research: MG-509 Reject and retain

Full note: docs/round3/research/mg-509-reject-and-retain.md (source S903).

- **Decision**: rejection only records a decision; material stays; restore withdraws it. **Rationale**: people need to
  back out of choices and recover quickly; undo must exist and be discoverable (S903). **Alternatives**: delete on reject
  (irreversible), hide without a record (not durable).
- **Decision**: removal only through the explicit, previewed MG-389 cleanup with its confirmation code. **Rationale**:
  autocreator section 5 (explicit deletion, no silent deletion of unique history). **Alternatives**: auto-expiry
  (silent deletion).
- **Decision**: append-only events rather than decision rows. **Rationale**: MG-389 treats any decision row naming a
  version as a reason to keep it, so decision rows would block the person's cleanup. **Alternatives**: decision row plus an
  MG-389 exception (changes MG-389 integrity rules).
