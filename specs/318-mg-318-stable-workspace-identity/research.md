# Research: MG-318 Stable workspace identity

Sources: S367 (RFC 9562) and ADR R3-0001; see docs/round3/research/workspace-storage.md.

## UUID version
- Decision: version 7 (48-bit Unix ms timestamp, 4-bit version, 12-bit rand_a, 2-bit variant, 62-bit rand_b).
- Rationale: time-ordered keys give index locality in the SQLite B-trees (MG-319/MG-323) and a readable creation
  order; RFC 9562 section 5.7.
- Alternatives: v4 (no ordering), integer autoincrement (not mergeable across archives/branches), ULID (not an RFC).

## Monotonicity
- Decision: per-generator last value; when the candidate is not greater, increment the 74 random bits of the last
  value (carry into the timestamp on overflow). Mutex-protected.
- Rationale: RFC 9562 section 6.2 permits counter/random increment methods; strict order makes ties impossible.
- Alternatives: per-thread generators (no global order), atomic CAS loop (more complex, no benefit at this rate).

## Text form
- Decision: `<prefix>_<lowercase 8-4-4-4-12>`; input hex accepted in either case (RFC 9562 section 4).
- Rationale: kind visible in storage, logs and fixtures; prevents passing a task ID as a candidate ID.

## Security
- Decision: IDs are never authorization (RFC 9562 section 8). The default randomness is `std::random_device`
  (MSVC: OS cryptographic generator); IDs are unique, not secret.

## Timestamps
- Decision: `UtcTime{int64 ms}`; text `YYYY-MM-DDTHH:MM:SS.mmmZ` only; civil-date conversion by Howard Hinnant's
  public-domain-style days-from-civil algorithm reimplemented from the published arithmetic (independent code, no
  copy); range 1970-01-01..9999-12-31.
- Alternatives: `std::chrono::utc_clock`/`format` (MSVC supports, but leap-second handling and locale-free parsing
  are harder to pin); seconds precision (too coarse for event ordering).
