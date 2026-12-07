# Research: Paper v2 evidence pack assembly

## R1 Reuse the existing steps in-process
- Decision: call `claims_main`, `tables_main`, `lineage_main`, `reproduce_main`, `drift_main`, `cli_reference_main` and
  the run-all path with their argument lists, capturing the JSON they print; `citations.py` runs as a child process
  (`python -I ... --json`), because it is its own script.
- Rationale: one implementation of each step; the release adds only orchestration and the manifest.
- Alternatives: child processes for every step (slower, more process starts under load); reimplementing (rejected).

## R2 Reuse key
- Decision: MG-786's `REUSE_KEY` and `reuse_check` decide reuse; binary sha256 is not in the key. The manifest row's
  `result` is `reused` when run-all's summary says `reused`, `re-run` when it ran, else the not_run reason.
- Rationale: one rule for the pipeline and the release; MSVC binaries embed paths and link timestamps (Peng 2011,
  Sandve et al. 2013 rule 3: record exact versions, not artefact hashes).

## R3 Holm
- Decision: Holm only through `claims holm` (stats.holm, per family and round level, not_run members with p = 1 and
  named); the release reads family-table.json.
- Rationale: R6-002 forbids Holm anywhere else; the release check recomputes it to detect a stale table.

## R4 Citation and drift
- Decision: recorded as findings (Clarification Q2); a missing manuscript or paper folder is `not_run` with exit code.
- Rationale: fixing the paper is the research lead's step; docs/lab/paper/ stays read only.

## R5 Literature basis
- Peng 2011 (doi:10.1126/science.1213847): reproducibility spectrum; code and data linked to results.
- Sandve et al. 2013 (doi:10.1371/journal.pcbi.1003285): ten rules; track how every result was produced, record
  versions, link textual statements to results.
- Stodden et al. 2016 (doi:10.1126/science.aah6168): share data, code and workflows with permanent identifiers and a
  reproducibility appendix (the README and manifest).
