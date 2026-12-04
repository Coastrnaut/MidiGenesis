# Quickstart: RP-167

```bash
cd C:/GIT/MidiGenesis/.claude/worktrees/research-paper
REV=$(git rev-parse origin/main)
python -I docs/lab/eng-support/tools/rp167_mine.py --rev $REV --out docs/lab/eng-support/rp167-data.json
python -I docs/lab/eng-support/tools/rp167_check.py --report docs/lab/eng-support/process-friction.md --data docs/lab/eng-support/rp167-data.json
```

Expected: the check prints `0 errors`; a second miner run on the same revision writes a byte-identical JSON.
