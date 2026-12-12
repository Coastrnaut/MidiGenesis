# Quickstart: System requirements

Prerequisites: MG-1176 done; Python 3.12; the pilot folders listed.

1. `python -I manual/_env/rules.py --fixtures`: the six `sysreq-*` fixtures fail as their `expected.txt` says; all
   others still behave as expected; exit 0.
2. `python -I manual/_env/docs.py obligations`: writes `build/docs-inputs/obligations.tsv`; `git status` shows no change
   under `specs/`.
3. `python -I manual/_env/docs.py build` then `python -I manual/_env/docs.py rules`: 0 findings; the count line shows
   0 orphans and as many disposition rows as obligations.
4. Record the count line and run time in the commit message and gate evidence log.
