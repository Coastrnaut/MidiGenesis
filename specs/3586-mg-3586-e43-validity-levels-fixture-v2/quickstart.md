# Quickstart: MG-3586

```text
ctest -C Release -R "^evidence\.mg3586_e43_fixture" --output-on-failure
```

Expected: `mg3586_e43_fixture: OK` and `mg3586_e43_fixture_planted: OK (4 of 4)`.

## Evidence

2026-12-18, Windows Release, slot-7 (branch feat/mg-3586-e43-fixture-v2 from 08098016e):

- evidence.mg3586_e43_fixture passed (0.11 s): the manifest pins f4dac7d8...; the old hash 23440ee8... is kept with
  until MG-3586 and a reason; the fixture at 3c7357583 has that hash; with MG-1253's three changes undone (column,
  six piece values and six per-level zeros, registry size 133 to 132, relation digest back to dbace90d...) the new
  version equals the old one as JSON data, so 0 other numbers differ.
- evidence.mg3586_e43_fixture_planted passed (0.25 s): 4 of 4 refused (files, superseded, old_version, only_mg1253).
- Product guards (`agent-ninja-product`): 2394/2394; build 58 with 0 errors.
- `git diff 08098016e -- tests/evidence/entries/e43` is empty (FR-005).
