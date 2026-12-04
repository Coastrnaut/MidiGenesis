# Quickstart: validate RP-163

From the research worktree root:

```bash
python -I docs/lab/round6/tools/build_proposal.py      # renders the four artefacts
python -I docs/lab/round6/tools/validate_round6.py     # expect "errors: 0", exit 0
```

Expected: features > 60 (target about 180-195), experiments about 50-55, prompt sections = features,
gapped reasons covered = gapped total (79/79).

One-off checks (scratch, see tasks.md): every theme has a feature; every feature cost offline and blocker null;
every experiment feature reaches R6-061; Crossref spot-check of 10 DOIs. See [contracts/README.md](contracts/README.md).
