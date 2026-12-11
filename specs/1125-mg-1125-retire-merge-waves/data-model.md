# Data model: MG-1125

- **Wave list** `tests/fixtures/r8_waves/wave-NN.tsv`: header `# wave <NN> <retire|merge> <rule> <owner>`; rows `path<TAB>disposition<TAB>rule<TAB>last commit (40 hex)<TAB>target file|-<TAB>target heading|-<TAB>approval id`; at most 50 rows; one rule and one owner; no path containing `holdout`.
- **Approval** `tests/fixtures/r8_waves/approvals.tsv`: `approval id<TAB>path<TAB>words verbatim<TAB>time EST<TAB>session<TAB>research confirmation|-`; research rows (R23 steering history, R27) need a non-empty confirmation.
- **Count record N**: written by `docs-count --record` on the wave commit; lists rows and total.
- States per path: proposed (record) -> approved -> readers migrated -> landed (absent at head) | stayed.
