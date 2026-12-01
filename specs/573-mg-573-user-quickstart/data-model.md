# Data model: MG-573 User quickstart

No data change. Checker entities as in specs/572-mg-572-workspace-format-guide/data-model.md, plus:

| Entity | Source | Rule |
|---|---|---|
| Screenshot | `![alt](path)` in the guide | exists; `native-*.png`; under `.autonomy/evidence/MG-302/` or `docs/round3/ux/screenshots/`; PNG signature |
| Pending placeholder | line containing "Screenshot pending" | counted and reported |
| Obsolete name | bold menu path not in the command map | reported as OBSOLETE |
