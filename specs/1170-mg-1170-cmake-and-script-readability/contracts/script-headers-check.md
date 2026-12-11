# Contract: `mg_repo_check script-headers`

```text
mg_repo_check script-headers [--root DIR] [--exempt FILE]
```

- Scope: `cmake/*.cmake`, tracked `scripts/experiments/**/*.py`; step scripts are `scripts/experiments/eNN/analysis.py`.
- Rules: header comment (FR-001), step script at most 120 lines (FR-002), gate.cmake header lists exactly its
  functions and macros (FR-003).
- Exit 0 no findings; 1 findings; 2 bad option or unreadable exempt list.
- CTest: `governance.script_headers` (real tree) and `governance.script_headers_negative`
  (`--root tests/governance/script_headers/planted`, expects each planted file named).
