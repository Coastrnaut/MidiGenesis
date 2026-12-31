# Quickstart: MG-4782

```text
ctest --preset agent-ninja-release -R "^cli\.r7_theory_fixtures$" -j 8 --timeout 900 -V
```

Expected: the existing cases pass; the new case shows `studio.output.exists` with the manifest bytes unchanged, then a
replacement with `--overwrite`.
