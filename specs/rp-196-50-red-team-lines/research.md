# Research: RP-196

## D1. Line list
- Decision: b103 part-1 §3.1 (6470ba5b5): 32 b101 rows (B1, B2, M1-M13, m1-m17), 10 b82 (X1, M1, M3, M4, M8, m2, m3, m4,
  m6, m7), 6 b89 (C-06, C-07, C-08, C-11, C-13, C-14), notes n1, n2 = 50.
- Dispositions: 43 ACCEPT, 3 ACCEPT WITH AMENDMENT (M2, M4, M5), 2 COUNTER (m2, b82 m2), 2 unscored.

## D2. Section cites
- Decision: union of v6 §24 (2cdff825d) and the `[v6: id]` tag sections in v6.6 (0f22c0c34); v6.6 headings equal v6.5.
- Alternative: v6.5 only (rejected: v6.6 is the latest committed text; RP-190 may still move it).

## D3. Severity
- b101 headings (2 blockers, 13 majors, 17 minors); b82 headings (X1 blocker, M majors, m minors); b89 C-rows have no
  severity (conflict rows); n1/n2 unscored.

## D4. PASS authority
- Decision: only the §25 group reviewers, named, who wrote none of v6-v6.6. The author is not one (spec Clarifications).

## D5. Evidence state
- Decision: from b105 part-1-v6-changes.md A-D (owed items) and b103 §3.2; "text only" rows still need a reviewer.
- n1: b98 stats_r8.py/output still label the GEN arm "T" (lines 107, 175; output 44, 233): text not yet applied.
- n2: b98 part-4 "Reasons for A (I)" heading labels all reasons I: reviewer decides whether that closes n2.
