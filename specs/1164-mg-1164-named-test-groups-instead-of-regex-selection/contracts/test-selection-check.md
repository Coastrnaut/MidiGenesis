# Contract: `mg_repo_check test-selection`

```text
mg_repo_check test-selection [--root DIR] [--build-dir DIR]
```

- Scans CMakePresets.json, cmake/*.cmake, .github/workflows/*, CLAUDE.md except "Research lead", root `*.md`,
  `docs/**` outside `docs/lab/`, and the paths in `maintained-engineering-docs.txt`; never `specs/`.
- With `--build-dir`, compares registered `governance.*`/`docs.*` names with tests labelled `governance_docs`.
- Prints findings, then the exception and the excluded paths by rule. Exit 0 / 1 / 2 (bad option or unreadable file).
- CTests: `governance.no_regex_test_selection` and `governance.no_regex_test_selection_negative` (planted preset,
  CMake script, workflow, doc, and label-containment case).
