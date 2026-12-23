# Contract: draft fields of `studio revision show` and `studio history list` (MG-4147)

- `studio revision show --revision ID --json`: for an approval naming a draft, `result` adds `draft` {`revision`, `hash`},
  `draft_role`, `draft_model` (optional) and `edited` (boolean). Other versions: none of these keys.
- `studio history list --json`: each entry of `result.revisions` for such an approval adds the same keys; other entries do not.
- Additive: every existing key and exit code is unchanged.
