# Contract: `mg_repo_check parked-plan`

```text
mg_repo_check parked-plan [--root DIR] [--ledger FILE]
```

- Reads `tests/docs/parked_plan/*`, wave lists, the MG-1099 disposition list, `.autonomy/ledger.json` (phase field) and
  git objects for 3294afcef.
- Output: one finding per line (data-model Finding), then `parked-plan: <n> findings, <m> protected sources`.
- Exit 0 no findings; 1 findings; 2 bad option or unreadable list.
- CTest: `docs.parked_plan_protected` (real tree) and `docs.parked_plan_protected_negative` (planted trees: a wave row
  retiring a parked source, a missing protected path, a delivery entry missing from the list).
