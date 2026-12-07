# Contract: `mg_repo_check linux-dev-only [--root DIR] [--files FILE]`

- Scans Linux workflows under .github/workflows (`runs-on:` containing `ubuntu` or `linux`, or a file name starting
  with `linux`), CMakePresets.json and files under tests/r7/linux*. Without --files it walks the root (pruning build,
  out and .claude below the root).
- Exit 0, line `linux dev only: OK files=<n> linux_workflows=<k>`.
- Exit 1, one `DEFECT <file>:<line> Linux job or test names <label> ('<pattern>')` per match.
- `--self-test`: planted cases: holdout path in a Linux workflow, bin root in a Linux workflow, holdout prompts in a
  Linux test, private results repository in the presets: each refused; a clean Linux workflow plus a Windows workflow
  that names a bin root: accepted.
- CTest `governance.r7_linux_dev_only` (labels governance, timeout 300, judged by exit code): runs the check on the
  source tree and the self-test; prints `r7_linux_dev_only: OK ...`.
