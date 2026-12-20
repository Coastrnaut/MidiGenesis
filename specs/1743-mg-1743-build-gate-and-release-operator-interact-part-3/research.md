# Research: MG-1743

- **Decision**: one helper `resolveEvidenceRecord(root, file, binRoot)` used by both commands. **Rationale**: the run
  and run-preflight option parsing must agree on refusals. **Alternatives**: duplicate parsing (drift risk).
- **Decision**: inside-root test compares weakly canonical absolute paths with the existing case-insensitive-on-Windows
  `samePath`/prefix rule. **Rationale**: `..` and case tricks must not pass. **Alternatives**: string prefix (unsafe).
- **Decision**: relative `bin_root` resolves against the record's folder. **Rationale**: a record kept with its
  binaries stays portable; the in-root form keeps root-relative resolution. **Alternatives**: against the root (the
  record lives elsewhere, so root-relative would be surprising).
- **Decision**: exact HEAD == source_commit (`not_freeze_head`). **Rationale**: AC says "starts at the freeze head".
  **Alternatives**: the docs-only descendant tolerance of `--revision` (kept only for the in-root form).
- **Decision**: tests extend run_preflight.cmake with `-DCASES=freeze_record` instead of a new driver. **Rationale**:
  reuses the planting helpers; no new driver program, so no honesty entry. **Alternatives**: new script copying helpers.
- **Decision**: refusals before registered mode use exit 7 with a refusal code where the preflight report exists;
  both-records is a usage error (exit 2) like other option conflicts.
