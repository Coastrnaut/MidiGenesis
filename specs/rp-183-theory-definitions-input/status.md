# RP-183 status

- 2026-12-05: done. Research input for MG-725 (R6-176) in `docs/lab/eng-support/theory-definitions/`:
  `definitions.md` (9 rules plus key finding, each with definition, sources and locators, disagreements with
  recommendations, worked examples; 7 MG-725 hard negatives labelled; KK and Temperley 1999 profile values from agreeing
  open implementations, Albrecht-Shanahan marked GAP; located-finding JSON proposal), `fixture-cases.md` (per-rule
  cases, six key classes, contradiction cases, label JSON proposal), `README.md` (status, use, limitations, 14-source
  table). Throwaway checker `out/rp183/check_docs.py`: OK. Checklists: requirements 16/16, review 23/23; tasks 15/15.
  Analyze: 0 critical/high, 1 low (status vocabularies, both defined in definitions.md section 0).
- Decisions engineering must take before freezing: crossing persistence (`hn.crossing_one_onset`), hidden-interval
  step exception (Huron: either voice; alternative: upper voice), IAC breadth (Hutchinson vs OMT), Euclidean matching
  for `as`; verify Albrecht-Shanahan values against the 2013 paper.
