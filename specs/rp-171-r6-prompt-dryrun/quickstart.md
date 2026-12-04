# Quickstart: verify RP-171

```bash
python -I docs/lab/round6/tools/build_proposal.py      # re-render (deterministic)
python -I docs/lab/round6/tools/validate_round6.py     # expect errors: 0
grep -c "out/r6-evidence" docs/lab/round6/prompts.md   # every hit prefixed {main}/
grep -n "run_experiment.py E57" docs/lab/round6/prompts.md   # carries --bin-root
grep -c "\- \[ \]" specs/rp-171-r6-prompt-dryrun/checklists/*.md   # 0 per file
git status --short                                      # only docs/lab/round6/ and this spec dir from RP-171
```
