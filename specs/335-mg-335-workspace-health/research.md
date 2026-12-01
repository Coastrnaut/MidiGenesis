# Research: MG-335 Workspace health

## R1 - Free space

- **Decision**: Use the space available to the calling user (`std::filesystem::space(...).available`, which reports
  the caller's available bytes) for the margin check; report unknown when it cannot be read.
- **Rationale**: S594: with per-user quotas the bytes available to the caller may be less than the volume's free
  bytes; the caller's figure is what a save can actually use.
- **Alternatives**: total free bytes (rejected: ignores quotas).

## R2 - Integrity

- **Decision**: `PRAGMA integrity_check` + `PRAGMA foreign_key_check` + blob re-hash (MG-323 `integrityProblems`) at
  the open of a writing command and on `health`; a failure to run is "unknown" and treated as unsafe.
- **Rationale**: S595: integrity_check finds malformed records, missing pages, misordered entries, freelist
  problems and constraint violations but not foreign-key violations (hence foreign_key_check); quick_check skips
  index/unique checks, so the full check is used for the write gate.
- **Alternatives**: quick_check before every write (rejected: still O(N) per save and skips index checks).

## R3 - Sticky failures

- **Decision**: disk full, I/O, corruption and permission errors from a write make the guard refuse further writes
  until a recheck passes (autocreator.md section 5 "Save failures are sticky and actionable").
- **Rationale**: Retrying blindly after a disk-full or I/O error risks more partial work; busy/stale are retryable.

## Sources

S594 Microsoft Learn GetDiskFreeSpaceExW; S595 SQLite PRAGMA integrity_check / quick_check. Note:
docs/round3/research/mg-335-workspace-health.md.
