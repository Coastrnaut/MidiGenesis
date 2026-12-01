# Contract: scripts/round3_guides_check.py

```text
python -I scripts/round3_guides_check.py --feature MG-572|MG-573|MG-574 [--root DIR] [--ctest EXE --build-dir DIR [--config C]]
```

| Feature | Guide | Sections checked |
|---|---|---|
| MG-572 | docs/guides/workspace-format.md | schema, menus, shortcuts, tests, links |
| MG-573 | docs/guides/quickstart.md | menus, shortcuts, obsolete names, screenshots, links |
| MG-574 | docs/guides/professional.md | menus, shortcuts, workflow trace (every workflow cites a registered test), links |

- Output: one `<CLASS> <file>:<line> <detail>` per defect (classes SCHEMA, MENU, SHORTCUT, TEST, LINK, OBSOLETE, SHOT,
  TRACE), then `round3 guide MG-XXX: OK (...)` or `round3 guide MG-XXX: N defects`.
- Exit codes: 0 clean, 1 defects, 2 usage error (unknown feature, missing guide, ctest failure).
- Without `--ctest`, cited test names are checked against a static scan of the CMake files and test sources (weaker,
  reported as `tests: static`).
- No network, no key files, standard library only.
