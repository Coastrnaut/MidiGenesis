# Contract: `docs/lab/paper/tools/reread_audit.py`

Run from the worktree root as `python -I docs/lab/paper/tools/reread_audit.py <command>`; standard library only; no
network; reads only docs/lab/paper files; writes nothing except standard output. Output is deterministic: claims, works and lines are printed in sorted
order and JSON uses sorted keys, so two runs on the same files print identical bytes.

- `cites CXX` : prints JSON {work_key: [{"line": n, "text": "..."}]} for each counted work of claim CXX, using the
  matcher of research.md R4 on docs/lab/paper/manuscript.md. Exit 0.
- `check [CXX ...]` : validates the named (default: all present) reread files against contracts/reread-file.md and
  the manifest; prints one line per violation `CXX <work_key> <rule>: <message>` and a final coverage line
  `covered=<n>/<counted> missing=<n> duplicated=<n> extra=<n> files=<n>/20`. Exit 0 when no violation and, with
  `--complete`, all 20 files present and covered == counted; exit 1 otherwise.
- `counts [--markdown]` : prints per-claim and total verdict counts (links, ok, minor, major, hash_failed,
  changes_counted, manuscript_non_ok) as JSON or as a Markdown table for reread-summary.md. Exit 0.
- `pin-check` : recomputes the manifest invariant against evidence-register.json (counted pairs equal; digest equal
  to `_pin.register_sha256` or reports drift). Exit 0 / 1.
