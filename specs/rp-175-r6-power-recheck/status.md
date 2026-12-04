# Status: RP-175 Round 6 power recheck

- State: implemented; Spec Kit workflow done (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
- Outputs:
  - docs/lab/round6/power-recheck.md
  - docs/lab/round6/tools/power_recheck.py (standalone; `python -I`; standard library; prints JSON; exit 0)
- Checks:
  - coverage 18 contrast + 3 reanalysis, none missing or extra
  - two runs byte-identical
  - checklists requirements.md 16/16 and stats.md 18/18 ticked (0 unticked)
  - tasks T001-T013 done (T012-T013 added by converge)
- Findings: 14 of 21 entries flagged and 7 OK. E08 can never pass at the round level. E63 power is 0.37 at the
  family level and 0.07 at the round level (from the entry's own precision sentence). Expected non-trivial
  round-level Holm passes: 7.6; P(at least 10) = 0.08.
- Not done here (lead): applying the fixes in docs/lab/round6/tools/r6_experiments.py and re-rendering; committing.
