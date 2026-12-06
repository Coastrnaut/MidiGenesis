# Research: Hashed evidence bundle

## R1 Deterministic zip

- Decision: Python `zipfile` with explicit `ZipInfo` per entry: `date_time=(1980, 1, 1, 0, 0, 0)`,
  `external_attr = 0o100644 << 16`, `create_system = 3`, `compress_type = ZIP_STORED`, entries in sorted UTF-8 path order.
- Rationale: the zip format's earliest DOS date is 1980-01-01; reproducible-builds practice (fixed mtime, fixed order,
  fixed permissions) makes archives byte-identical; storing avoids any dependence on the zlib version.
- Alternatives: tar (not on every Windows reader), deflate (zlib-version dependent bytes).

## R2 Volatile values

- Decision: three rules: a key list (contracts/bundle.md), any JSON string holding an ISO 8601 UTC time or an absolute
  path, and in text files the same two patterns replaced by `<utc>` and `<path>`.
- Rationale: a two-run probe of the planted pipeline (dev binaries) showed the differing bytes: manifest `ended_utc`,
  attempt-log `envelope_sha256`, run-log time stamps and the summary's raw-manifest sha256; every other file was
  byte-identical.
- Alternatives: per-file schemas (brittle as entries are added).

## R3 Where the bundle lives

- Decision: `bundle.zip` and `bundle-manifest.json` in the run folder (gitignored out/); both excluded from bundle input.
- Alternatives: a sibling file (would need a second path argument for run-all).

## R4 Float formatting

- Decision: floats rounded to 12 significant digits (`float(f"{x:.12g}")`) then `repr`; integers unchanged.
- Rationale: removes last-digit noise from summation order while keeping every statistic the paper prints (6 digits).
