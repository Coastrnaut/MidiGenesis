# Quickstart: Citation check drops the old docs/pdf fallback

```sh
for g in recount cache keys pins; do python -I tests/r6/paper/citations/test_citations.py $g; done
```

Expected: four `OK` lines. The before/after comparison and its result are in [evidence/equivalence.md](evidence/equivalence.md).
