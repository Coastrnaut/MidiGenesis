# Research: MG-870

## R1 Fingerprint instead of full expected output

- **Decision**: a fixture holds the exit code, a ledger change line (`ledger unchanged` or `ledger changed: N diff
  lines, sha256 X` over `git diff --no-index -U0` without headers), one `file NAME sha256` line per compared file, and
  the normalized stdout.
- **Rationale**: a full expected ledger per case would add ~870-record files per case (megabytes); the diff hash
  detects any byte change while staying small. Stdout is kept in clear text so a failing case is readable.
- **Alternatives**: full expected ledgers (too large); stdout only (misses a changed write).

## R2 Pinned ledger

- **Decision**: cases start from `git show <LEDGER_REV>:.autonomy/ledger.json`, `LEDGER_REV` a main commit merged
  right before recording, set once in `cmake/MidiGenesisLedger.cmake`.
- **Rationale**: the live ledger grows with every record; fixtures from it would break at each ledger commit.
- **Alternatives**: normalizing the last id and counts (tried; too many volatile lines); synthetic ledgers (lose the
  real-data coverage the differential tests had).

## R3 Machine-dependent lines

- **Decision**: drop `info: local evidence not available ...` always; cases may drop more lines with
  `CASE_STDOUT_DROP`.
- **Rationale**: since the 2026-12-05 history rewrite `.autonomy/evidence/` is local, so the count depends on the
  machine.

## R4 Parity before deletion

- **Decision**: run the old differential harness on the pinned commit with both tools for every carried-over case,
  write `parity.md` (commit, counts, differences and resolutions, log sha256), then record fixtures and delete.
- **Rationale**: the fixtures inherit the trust of the differential run (constitution V).

## R5 Legacy test names

- **Decision**: the seven names run case subsets on the new harness; a coverage map in `parity.md` maps every
  test method of the deleted harnesses to a case or a reason.
- **Rationale**: gate manifests and ledger records name these tests (spec US3).
- **Alternatives**: retire the names with a last-verdict record (rejected: the acceptance keeps all names).

## R6 Engineering amendment

- **Decision**: `cpptools2` carries `"research": "none"`, its MG ids in `mgOnly`, its plan entry only in the active
  plan; `round6_migration` counts the ids as records but not as R6 plan entries or id-map features.
- **Rationale**: `round6-plan.md` must stay a render of the research proposal; an engineering request has no R6 id.

## R7 round6_bootstrap.py

- **Decision**: its two subcommands that import or run ledger.py exit 2 with the mg_ledger successor until MG-873.
- **Rationale**: a clear refusal is better than an ImportError; deleting the script is part B.

## R8 reports_diff baseline side

- **Decision**: `_evidence_diff` compares all three generated pages (feature evidence, owner review, baseline
  report) with fixtures; the baseline_check.py comparison goes with the Python render.
- **Rationale**: the harness no longer starts Python; the fixtures were recorded after all three were equal. The
  baseline_check.py script itself stays until MG-873.
