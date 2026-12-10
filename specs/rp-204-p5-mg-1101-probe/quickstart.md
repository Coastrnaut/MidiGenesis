# Quickstart: re-check RP-204

From the research worktree in Git Bash (no build, no binary, no send):

1. Protocol hash: `git show main:docs/lab/engineering/runs/p5-protocol.md | sha256sum` → the sha256 in p5-check.md.
2. Lead files: `cd C:/GIT/MidiGenesis-tmp && sha256sum p5-run.sh p5-run-test.sh k5-p5-test*` → matches the record (a
   different driver sha means the record no longer covers that driver).
3. Test summary: `grep -E "^(PASS|FAIL|TOTAL)" <named log> | grep -c FAIL` → 0 for GO.
4. Grep receipt: the command in p5-check.md §5 → same hit list; values column 0.
5. Spec check: `grep -c "\- \[ \]" specs/rp-204-p5-mg-1101-probe/checklists/*.md` → 0 each.
