# MG-580 Final reconciliation: research notes

No new external source. The extension builds on the repository's own MG-301 reconciliation (rules R1..R10, its
53-case suite), the ledger's Round 3 activation record (`round3` block; provenance `docs/lab/engineering/rounds/round3/ledger-append.json`),
the evidence index and owner review generators, and the MG-571 release readiness gate.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Scope from the ledger's `round3` declaration | activation record; keeps MG-301 fixtures unchanged | a `--scope` flag (a forgotten flag silently reconciles 301 IDs) | round3 suite: scope 581, inconsistent count, no block -> 301 |
| Round 3 IDs defined once in `autocreator.md` only | autocreator.md section 8 | accept duplicates across plans | duplicated heading, heading in an archive, missing row |
| Stale generated indexes are next actions; missing IDs are errors | indexes are regenerated after every ledger record | fail on staleness (would fail between every record and regeneration) | stale index/owner review; missing ID; missing file |
| Readiness reported, only its integrity errors fail | MG-571 statuses are known limitations, already recorded | fail on readiness no-go (would hide the identifier result behind performance/CI limits) | readiness unavailable, summary with HOLD, integrity error |

Limitations:

- The tool trusts recorded logs and digests; it re-runs nothing.
- Freshness of the evidence index and owner review is checked only when their generators are present in the root.
- "complete" is an identifier and evidence statement, not a quality, usability or release statement.
