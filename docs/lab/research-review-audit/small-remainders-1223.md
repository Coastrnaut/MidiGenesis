# The small open remainders of 21 research items (R101, 2026-12-23)

Branch research-runs101, from origin/research/paper at c401a7ae1a.

## Plan (written before any remainder was judged)

Items: RP-189, 221, 224, 269, 323, 415, 417, 419, 424, 486, 489, 490, 494, 502, 591, 671, 702, 725, 735, 751, 761.

1. For each item, copy the remainder from the last outcome line and the acceptance text from `docs/lab/paper/ledger.json`.
2. Look whether the remainder is still true today: the page it names, the code on main at c5a5429958 (`git show`), the engineering
   ledger copy (06:52 today) and the list of ids allocated after it.
3. Give one verdict: **finished** (evidence beside the acceptance text), **finished here** (text or page in docs/lab), **waits for
   engineering** (an id that I read and whose text covers the point; else a ready item with evidence, change, test and plant), or
   **close, not worth it** (reason; the lead decides).
4. An engineering id covers a remainder only if its title or acceptance asks for it. A passed id must also show in the code.
5. The eleven rejected ideas in `docs/lab/paper/findings-backlog.md`: exact old and new row, tried on a copy.
6. Method check: five items by `random.Random(1223).sample(list above, 5)`; for each, look for evidence for the opposite verdict.

Nothing is run from the product. No ledger, paper or frozen file is changed. Each finding says ran, read or inferred.
