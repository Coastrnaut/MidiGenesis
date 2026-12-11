# Research: reproduction labels (MG-1162)

## R1. Where per-entry verdicts come from

- **Decision**: the MG-954 track document (`midigenesis.r7.reproduce_track.v1`), `entries[].label` with the tokens
  `reproduced`, `reproduced_within_tolerance`, `failed`, `not_reproduced`. The leg record's `entry_verdicts` carries
  research's spelling (FR-011): `reproduced`, `reproduced within tolerance`, `failed`, `not reproduced`, mapped one to
  one; any other token refuses the leg naming the entry (FR-006).
- **Rationale**: one source of truth for per-entry verdicts; research quotes its own spelling in the receipts.

## R2. Origin rules (FR-001, FR-003, FR-010, FR-013, FR-015), first match wins

1. leg did not run -> `not_run`
2. `patch_status` = `patched` -> `patched`
3. host Windows and `record_host` true -> `same-host`
4. host record shows WSL -> `WSL host and toolchain change`
5. host macOS with `macos_build_log_sha256` and `macos_host_record_sha256` both present, both files hashed equal to the
   given values, and the build log naming the leg's `source_sha` -> `independent (verified)`
6. host macOS otherwise, or native Linux -> `same-team cross-platform (independence not verified)`
7. Windows not on the record host -> refused (`no origin label for a Windows leg off the record host`): the set has no
   label for it and inventing one would overstate.

## R3. Patch detection (FR-009)

- **Decision**: `patched` when the build record lists any applied patch, or its `source_tree_hash` differs from
  `git rev-parse <source_sha>^{tree}` in `--root`; refused when `source_tree_hash` is missing or `source_sha` is not a
  commit in `--root`.

## R4. Outcome rules (FR-005, US3, edge cases), first match wins

1. not run, patched, or inputs missing -> `unavailable`
2. ran with zero compared entries -> `unavailable`
3. any `failed` or `not_reproduced` entry -> `failed`
4. any `reproduced_within_tolerance` entry -> `tolerance`
5. every entry `reproduced` -> `exact`

## R5. label_conflict (FR-012)

- **Decision**: `yes` when the emitted origin is not among the labels the protocol file allows for that `leg_id`
  (`patched` and `not_run` are always allowed, RP-222 rules 3-4), or when the leg id is not in the protocol file; else
  `no`. Outcome rules are applied by this same code, so an outcome conflict can only come from a forced claim, which is
  refused instead. Labels stay as emitted.
- **Protocol file**: `leg_id<TAB>allowed origin labels (separated by |)`, research's data (RP-222 §2), passed with
  `--protocol`; the planted test uses its own copy.

## R6. Claims (US2)

- **Decision**: `--claim-origin LABEL`: when given and different from the derived origin, the command refuses (exit 7, the MG-1023 refusal code; lead decision replacing exit 1)
  naming the reason (for a patched leg: the patch list or the tree mismatch). `same-commit` is accepted as a claim word
  meaning `same-host` and is refused for any patched leg.
