# Research: MG-1021

- Decision: Round 4 ids from `ledger.round4.baseline_count` (581) and `ledger.round5.baseline_count` (611) plus the
  feature list: exactly MG-582..MG-611, equal to the 30 `#### MG-NNN` headings of round4-plan.md today (checked by
  grep at plan time). Rationale: typed, already recorded, keeps `feature_round3` failing. Alternative: any ledger id
  (rejected: accepts Round 3 ids, changes a planted verdict); a typed list inside the catalogue resource (rejected:
  changes embedded product bytes).
- Decision: `stale_md` moves behind `--docs-view` (F44 docs-view class), test `docs.ia_catalogue_view`. Alternative:
  retire it (rejected: the view is still published until F43 decides).
- Decision: inventory.json stays an input (typed JSON, MG-302 enumeration); its location under docs/lab is a
  docs-restructure item (F43/F44), noted in the assertion map.
- Lead decision (reversible): MG-1021 migrates this one check; the other 61 A.R rows stay with MG-1087.
- T001 check (implement): ledger round4.baseline_count = 581 and round5.baseline_count = 611, so the typed range is
  MG-582..MG-611, the same 30 ids as the plan headings.
