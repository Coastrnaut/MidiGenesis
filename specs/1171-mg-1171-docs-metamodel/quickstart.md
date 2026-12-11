# Quickstart: Docs metamodel

Prerequisites: Python 3.12 (standard library only). MG-1172 and MG-1173 are not needed for the steps below.

1. Check the fixtures: `python -I manual/_env/rules.py --fixtures`. Expected: `fixtures: 8 of 8 as expected`, exit 0.
2. Check the positive fixture alone: `python -I manual/_env/rules.py --records manual/metamodel/fixtures/positive`.
   Expected: `0 findings`, exit 0.
3. Check one negative: `python -I manual/_env/rules.py --records manual/metamodel/fixtures/cycle`. Expected: one
   `cycle` finding naming the three records in order, exit 1.
4. After MG-1172: `python -I manual/_env/docs.py rules` gives the same results.
5. After MG-1173: the docs job's `rules` step passes; record the job run as this feature's acceptance evidence.
