# b88: silent-offline-fallback text in manuscript and technical report (rulings §70, §72)

Pre-result text only; no RC1 value inserted. Each anchor occurred exactly once before the edit.

## Insertion 1: docs/lab/paper/manuscript.md

Old anchor:

```text
beside it.

### 6.2 Slots C-H
```

New text:

```text
beside it.

Every results row of a paid line carries a suffix fixed before any count was read (rulings §70.3): "includes offline fallback parts where roles were truncated (U = __, L = __)". U is the number of truncated role answers on the line, an upper bound (not every one ended in a fallback); L, given only where the route names the roles, is a lower bound on roles affected. Both are process counts, filled only after the runs end; until then they stay blank. No row gives a count of affected songs (Section 8.2, item 19).

### 6.2 Slots C-H
```

## Insertion 2: docs/lab/paper/manuscript.md

Old anchor:

```text
matrix, with interval) and E46 (slope of wall time on note count), which are labelled exploratory association.
```

New text:

```text
matrix, with interval) and E46 (slope of wall time on note count), which are labelled exploratory association.
  E44's registered row did not run on record: it is reported as not run (class D, final; rulings §72), not as an
  association. E44-r2-analysis, an analysis-only line beside it, is reported apart as exploratory, enters no Holm
  computation and is classed only when it ends.
```

## Insertion 3: docs/lab/paper/manuscript.md

Old anchor:

```text
19. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
```

New text:

```text
19. **Silent offline fallback in the RC1 build.** In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without recording it. The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. The build kept no per-role record, so the number of affected songs is not known. For each paid line we report the number of truncated role answers as an upper bound and, where the route names roles, a lower bound on roles affected. Results that compare or describe model-written music hold only for "the product as shipped, including any offline fallback". They are not estimates for fully model-written songs. The defect has been reported for repair (MG-1141). Any later study will count fallback parts per role and treat a song with one as not model-written. This role path is separate from the plan validator, which refuses an invalid plan with no silent fallback (Section 3.1).
20. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
```

## Insertion 4: docs/lab/paper/technical-report.md

Old anchor:

```text
Project sizes, memory and build time were not measured.

### 9.3
```

New text:

```text
Project sizes, memory and build time were not measured.
14. **Silent offline fallback in the RC1 build** (added with manuscript Section 8.2, item 19; it does not touch
    X1-X7). In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without recording it. The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. The build kept no per-role record, so the number of affected songs is not known. For each paid line we report the number of truncated role answers as an upper bound and, where the route names roles, a lower bound on roles affected. Results that compare or describe model-written music hold only for "the product as shipped, including any offline fallback". They are not estimates for fully model-written songs. The defect has been reported for repair (MG-1141). Any later study will count fallback parts per role and treat a song with one as not model-written. This role path is separate from the plan validator, which refuses an invalid plan with no silent fallback (Section 2.1, step 3 of the AI song flow).

### 9.3
```
## Skipped

- E32 two-scale note (rulings §72): skipped. The manuscript never gives E32 a class letter (evidence or reuse); E32
  appears only in Section 4.5, Table 11 (items 26, 27, 29, 30) and Slot H (part 2 not run), so there is no place
  where E32 is classed.
- Literature records untouched, so integrate.py and build_sources.py were not run.

## Notes for the lead

- The technical-report anchor in insertion 4 was corrected after the first pass: its cross-reference reads
  "Section 2.1, step 3 of the AI song flow" (the technical report's validator text), not "Section 3.1".
- Existing "no silent offline fallback" sentences (manuscript lines ~253, ~277, ~390; technical report ~328) describe
  the plan validator's refusal path and stay correct; the new limitation says the role path is separate.
