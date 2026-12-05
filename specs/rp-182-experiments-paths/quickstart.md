# Quickstart: validating RP-182

1. Before: `python -I docs/lab/round6/tools/build_proposal.py` then record the entry hashes of `experiments-r6.md`
   (`validate_round6.entry_hashes`) to `out/rp182/hashes-before.json`.
2. Apply the rewrite (one-off helper in `out/rp182/`), regenerate twice; the two outputs are byte-identical.
3. `python -I docs/lab/round6/tools/validate_round6.py` reports `errors: 0`.
4. Entry hashes after equal `hashes-before.json` (42 of 42).
5. `git grep -n "scripts/r6/" -- docs/lab/round6 docs/lab/eng-support` lists only occurrences named in the table's
   "Kept occurrences" section.
