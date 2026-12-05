# Data model: MG-855

- **Planted case**: name, writer (builds a root under a directory from the live repository), expected exit code,
  expected output needles, optional subcommand arguments (`DIR/<name>.args`).
- **Parity record** (`tests/repo_check/parity/r6-279.json`): batch, mg, note, checks[] with check, tests[], replaces[],
  cases[] (case, old {exit, defects, defects_digest}, new {...}); read by `mg_repo_check batch-parity`.
- **Inputs** (unchanged): IA catalogue JSON and panel reference (MG-605), A/B protocols and prompt pin sources
  (MG-625/628), task success record and summary (MG-606), gate test surface list and gate report (MG-608).
