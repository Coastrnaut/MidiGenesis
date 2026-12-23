# Quickstart: MG-4237

Build (when the lead allows): the Release tree with `mg_core_tests` and `midigenesis_ws`.

```text
ctest -N -R "^(core\.mg4237_key_flip_recheck|cli\.mg4237_key_flip_auto_run)$"     # must list 2 tests
ctest -R "^(core\.mg4237_key_flip_recheck|cli\.mg4237_key_flip_auto_run)$" --timeout 900
```

Expected:

- `core.mg4237_key_flip_recheck`: prints the before/after estimates and shares of the flip edit, `kept_estimate_flipped`
  with a warning under the default, `broken` under `estimate_v1`; the share-lowering and declared-key edits are broken; the
  undeclared-key song is broken; the planted old rule fails the acceptance; ends `mg4237_key_flip_recheck_check: OK`.
- `cli.mg4237_key_flip_auto_run`: the mock-script run's re-check step has reason `kept`, a warning and `key_check`;
  the same run with `--key-recheck estimate-v1` has `orch.recheck.broken` naming `brief.key`; `--key-recheck maybe` exits 2;
  ends `mg4237_key_flip_auto_run: OK`.

Related tests that must stay green: `core.r6_recheck_gate`, `backlog.r8_368.ac01`,
`backlog.cap_0550.ac01_re_check_whole_song_after_local_repa`, the auto CLI suite (`cli.auto_.*`) and the E29 trace oracle
test registered from tests/cli/studio/analyze_outputs/auto_trace_cli.cmake.
