# Contract: rescue note (MG-1624)

- `midigenesis_ws export DIR --out F` (mid, mgproj, json): stderr line with the note text; `--json` result gains
  `"not_kept": {"other_versions": a, "other_branches": b, "pending_proposals": c, "text": "..."}`. Archive: unchanged.
- `studio snapshot --out F`: `output.not_kept` as above.
- Exported bytes and the stdout text line are unchanged.
