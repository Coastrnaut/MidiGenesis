# R8 amendment 1 (2026-12-17, after the owner's go, before the draw)

Written after the owner's go ("go ahead with R8", 2026-12-17) and before any title was drawn, candidate generated or
score seen. It fills values the frozen plan (r8-route-attainment-prereg.md, sha256 4e0c6b6e...) left to "freeze time".

1. Eligible titles: 001-200 minus (a) the 8 strict passes at the R8 freeze (057 075 076 103 133 137 148 169), (b) every
   RQ6 title, including dropped pairs (001 002 004 008 012 014 018 031 054 060 063 073 091 103 134 146 174 186 194 199),
   (c) every title the owner is recorded as having heard (addendum 1: 001 002 031 057 060 063 073 076 087 089 117 135
   146 161 167 169). Below 90 is read from each title's O under the scorer copy (all eligible O are below 90).
2. Draw: Python random.Random(20261217).sample(sorted(eligible ids), 30), script and output committed with this file.
3. Budget per title per route: at most 40 scored candidates and 30 minutes wall clock, whichever comes first; the route
   stops at the first candidate that passes every guard with CHART above 90.
4. MECH search: from O, repeat: apply one R7 operator (C1-C8, uniform choice, seeded per title) to the current best,
   score it, keep it if it passes every guard and raises CHART; compositions arise from accepted steps. Scorer: the pinned
   v1 copy (research-r/scorer-f19, sha256 57375d3d...). Run by research.
5. MUSIC search: the Music lane's standard method (decision 143) from O under the same budget, with candidate counts and
   times logged per title; R7 operators only as part of a stated musical edit. Run by Music.
6. Guards: the frozen rule version of decision 146 at the R8 freeze (CHART v1, RG7, pcset30 harmony, HD1, silent and
   length checks) plus the decision 160 entropy guard; hook survival reported (decision 161).
7. Blind judging (M2) is a separate step after both routes finish; its listening folder and key follow the RQ6 protocol
   and addendum 2.
