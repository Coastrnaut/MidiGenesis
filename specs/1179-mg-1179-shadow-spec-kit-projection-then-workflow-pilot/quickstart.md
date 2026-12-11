# Quickstart: Shadow projection

Prerequisites: MG-1172 docs environment, MG-1173 docs job.

1. `python -I manual/_env/docs.py --fixtures`: the three `shadow-*` fixtures fail as their `expected.txt` says.
2. `python -I manual/_env/docs.py specs-guard --before`, then `projection`, then `build`, then `specs-guard --after`:
   exit 0 each; `git status` shows nothing outside `build/`.
3. `python -I manual/_env/docs.py pilot-check --planted specs/9999-pilot`: exits 1 with `pilot-unapproved` while no
   amendment exists.
4. Record the counts and times in the commit message and gate evidence log.
