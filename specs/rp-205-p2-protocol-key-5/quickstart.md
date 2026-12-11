# Quickstart: re-check RP-205

Git Bash, research worktree; no build, binary or send.

1. `git show main:docs/lab/engineering/runs/p2-protocol.md | sha256sum` and the same for `p2-order.txt` → record §A1.
2. `cd C:/GIT/MidiGenesis-tmp && sha256sum p2-run.sh p2-run-test.sh p2-chain-wait.sh k5-p2-test.out` → record §A4.
3. `grep -E "^TOTAL" C:/GIT/MidiGenesis-tmp/k5-p2-test.out; grep -c "^FAIL" C:/GIT/MidiGenesis-tmp/k5-p2-test.out` → summary and 0.
4. Release record §B: 4 fact rows; overall line "not released" unless 4/4 sourced.
5. `grep -c "\- \[ \]" specs/rp-205-p2-protocol-key-5/checklists/*.md` → 0 each.
