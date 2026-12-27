# Contract: history section filter (MG-1619 widening of MG-387)

- `HistoryQuery::section` ("bar:<n>" or a label) matches a version when `HistoryEntry::sections` holds that section; the touched rule is
  data-model.md. Index and `scanHistory` share `historyFacts`, so their results stay equal.
- Every version matched before MG-1619 is still matched (the rule only adds sections).
