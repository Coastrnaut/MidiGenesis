# Research: Plain identifiers in include/ and the Qt-free core

Measured read-only on `c034e1d7c` with a plain case-blind word search over the area (the inventory gives exact rows).

## R1 - Identifiers

Non-comment matches in the area: `pyRound6` (declared in `analysis/experiment_stats.h` and `midi/smf_doc.h`) and
`round6` in `src/analysis/adherence/adherence_instrument.cpp` (55 uses in all) round a number to six decimals; no
other identifier carries a round word.

- Decision: no identifier is renamed; the phrases `pyRound6` and `round6(` go to the other-meaning list.
- Rationale: renaming a rounding helper would remove no round wording and would touch ports compared with Python.
- Alternatives considered: renaming to `roundTo6Decimals` (rejected: no wording gain, wider diff).

## R2 - String literals

| Kind | Example | Decision |
|---|---|---|
| Generated file text | critique-set manifest `r6_id`, metric-card and relation page headings, taxonomy heading | kept: the files are committed and compared (core.*_check tests) |
| Provenance written into outputs | `kWrittenBy` in `corpus_attributes.cpp` | kept: recorded attribute text |
| Paths of dated records | `kMetricCardsPagesFolder`, `kV2DefinitionsPath`, `fixtures_v1.cpp` DEFINITIONS | kept: MG-1195 moves the records and updates these readers |
| Test names in messages | `governance.r6_stats_parity` in validate strings | kept until MG-1165 |

## R3 - Comments

Most rows are history tags: "MG-NNN (Round N group)" or "(MG-NNN, Round 8 F08-5, R8F08-AC04)". Rule (contract):
drop "Round N" and drop round-prefixed plan ids where an MG id is in the same comment; keep group ids (G4, F08-5);
keep the MG id. A comment naming a dated record path or a test name stays (R2). "Round 3 rule" in
`ai/privacy_summary.h` becomes "the transcript rule" with its MG id if present.

## R4 - Persisted keys and migration

No project, workspace or schema key in the area carries a round word (R2 lists only generated pages, a manifest key
of a frozen file and paths). So no migration is added; the acceptance "old project files still load" is shown by the
existing legacy-import and project load tests passing unchanged.

## R5 - Evidence

`evidence/ctest-before.txt`, `ctest-after.txt`, `summary-before.txt`, `summary-after.txt`, `kept-lines.tsv`
(file, line, reason: `persisted`, `test-name`, `dated-path`, `other-meaning`, `plan-id`).
