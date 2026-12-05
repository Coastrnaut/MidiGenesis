# Quickstart: validate RP-187

Prerequisite: the map exists outside the repository (engineering's backup folder); the helper lives in the gitignored
`out/rp187/`.

1. Re-scan: `python -I out/rp187/scan.py scan` → 0 places outside the exempt list (see status.md).
2. Round 6: `python -I docs/lab/round6/tools/build_proposal.py` twice → no diff between runs and against HEAD;
   `python -I docs/lab/round6/tools/validate_round6.py` → `errors: 0`, 42 experiments.
3. Frozen files: `git diff <base> -- docs/lab/round6/experiments-r6.md docs/lab/round6/ledger-proposal.json
   docs/lab/paper/preregistration.json docs/lab/paper/exp/x8-plan.md docs/lab/paper/v2/decision-rules.md` → empty;
   decision-rules sha256 = `0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd`.
4. `python -I docs/lab/eng-support/tools/rp167_check.py` → 0 errors.
5. `git diff --stat <base>` touches no docs/lab/engineering/**, docs/lab/paper/ledger.json or RP-185 script.
6. Diff word check: every changed hex token keeps its length.
