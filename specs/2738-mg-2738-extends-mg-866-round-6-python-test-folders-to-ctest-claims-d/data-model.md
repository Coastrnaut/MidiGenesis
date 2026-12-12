# Data model: MG-2738

- **Record** (`tests/repo_check/parity/*.json`): `mg`, `checks[]` with `check`, `tests`, `replaces`, `cases[]`
  (`case`, `old`/`new`: `exit`, `defects`, `defects_digest`).
- **Negative case**: `old.exit != 0`. **Reason recorded**: `old.exit == 2`, or `old.defects >= 1` and
  `old.defects_digest != "e3b0c44298fc1c14"`.
- **New defects**: `check <c> replaces a harness but records no negative case`;
  `check <c> case <k>: negative case records no failure reason (no defect line)`.
