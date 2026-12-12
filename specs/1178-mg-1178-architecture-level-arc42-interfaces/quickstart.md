# Quickstart: Architecture level

Prerequisites: MG-1177 done for the pilot; Python 3.12.

1. `python -I manual/_env/rules.py --fixtures`: the six `arch-*` fixtures fail as their `expected.txt` says; exit 0.
2. Refresh `manual/architecture/interfaces.tsv` by hand from a built tree's `--list-commands` and MCP tool list; commit it
   with the build commit on its first line.
3. `python -I manual/_env/docs.py build` then `python -I manual/_env/docs.py rules`: 0 findings; count line shows 0
   unmapped pilot requirements.
4. Record the count line and run time in the commit message and gate evidence log.
