# Quickstart: Stakeholder needs

Prerequisites: Wave 0 accepted (MG-1171..MG-1175); Python 3.12.

1. `python -I manual/_env/rules.py --fixtures`: every fixture, including the five `needs-*` folders, behaves as its
   `expected.txt` says; exit 0.
2. `python -I manual/_env/docs.py build` then `python -I manual/_env/docs.py rules`: 0 findings on the real manual; the
   count line is printed.
3. Read the count line: "none yet" is expected to be high until MG-1177 writes `req` records.
4. The docs job (MG-1173) passes; record its run in the commit message and gate evidence log.
