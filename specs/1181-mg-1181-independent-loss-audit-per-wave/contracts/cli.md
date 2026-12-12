# CLI contract: MG-1181

`mg_repo_check wave-audit --root DIR [--resolved DIR]`

- `--resolved DIR`: folder of spec.md copies obtained through MG-1180's resolver for folders already retired (named
  `<mg-id>.spec.md`).
- Output: one line per finding, `<CODE> <wave-id> <source> <obligation>: <plain message>`, then
  `wave audit: OK (<n> waves, <m> obligations)` or `wave audit: <k> findings`.
- Exit 0 no findings, 1 findings, 2 bad option or unreadable input. Reads tracked files only.
