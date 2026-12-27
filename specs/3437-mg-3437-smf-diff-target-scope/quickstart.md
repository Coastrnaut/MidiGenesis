# Quickstart: MG-3437

```text
ctest --preset agent-ninja-release -R "^cli\.(mg_3437|r7_smf)" --timeout 900
```

Expected: `cli.mg_3437.smf_diff_target` prints `smf_diff_target: OK`; the scoped edit gives `out_of_scope_changes` 0,
the two planted changes give more than 0, the three bad targets are refused; `cli.r7_smf*` still pass.

By hand: `midigenesis_ws studio smf diff --a before.mid --b after.mid --what notes --target Lead:5-8 --json`
(see [contracts/smf-diff-target.md](contracts/smf-diff-target.md)).
