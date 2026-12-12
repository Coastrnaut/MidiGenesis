# Contract: `mg_repo_check jargon`

```text
mg_repo_check jargon [--root DIR] [--list FILE] [--glossary FILE] [--allowed FILE]
```

- Defaults: `tests/docs/jargon/maintained-docs.txt`, `docs/glossary.md`, `tests/docs/jargon/allowed-words.txt` under the root.
- Output: one finding per line (data-model Finding), then `jargon: <n> findings in <m> docs`; notes for unused entries.
- Exit 0 with no findings; 1 with findings; 2 on a bad option or unreadable list, glossary or allow-list.
- CTest: `docs.jargon_check` (real tree, expects 0), `docs.jargon_check_negative` (`--root tests/docs/jargon/planted
  --list list.txt --glossary glossary.md --allowed allowed.txt`, expects exit 1 and each planted file and line named)
  and `docs.jargon_check_selftest` (`--self-test`, the check's own planted cases).
