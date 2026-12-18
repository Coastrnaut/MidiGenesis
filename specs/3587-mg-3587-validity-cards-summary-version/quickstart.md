# Quickstart: MG-3587

```text
ctest -C Release -R "^evidence\.mg3587_validity_cards" --output-on-failure
```

Expected: `mg3587_validity_cards: OK` and `mg3587_validity_cards_planted: OK (7 of 7)`.

## Evidence

2026-12-18, Windows Release, slot-7 (branch feat/mg-3587-validity-cards-version from 08098016e):

- evidence.mg3587_validity_cards passed (0.46 s): 1 card-results file (E-41.json) listed with its sha256 and no
  unlisted one; 134 pages (133 cards and index.md) rendered by `midigenesis_ws studio metrics card --all --results`
  and equal to the committed ones; previous-untested-1488/ equal to 2f8f8241e; 8 summary rows traced to E-41.json with
  the index's source result; the E41 standing equal; version "untested 771, failing 8" named by version.json.
- evidence.mg3587_validity_cards_planted passed (4.29 s): 7 of 7 refused (cards; index_files x3: unlisted E-99.json,
  E-41.json missing, digest changed; previous_version; summary x2: verdict, untested count), and the unplanted copy passes.
- Targeted `^evidence\.`: 153/153. Product guards (`agent-ninja-product`): 2394/2394; build 59 with 0 errors.
- `git status` clean after the runs; no change under docs/lab/engineering/rounds/round6 or metric-cards (FR-005).
