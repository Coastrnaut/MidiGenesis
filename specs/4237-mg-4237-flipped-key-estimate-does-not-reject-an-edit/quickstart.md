# Quickstart: MG-4237

Build (when the lead allows): the Release tree with `mg_core_tests`, `midigenesis_ws` and `test_album_loop_panel`.

```text
ctest -N -R "^(core\.mg4237_key_flip_recheck|cli\.mg4237_key_flip_auto_run|test_album_loop_panel)$"     # must list 3 tests
ctest -R "^(core\.mg4237_key_flip_recheck|cli\.mg4237_key_flip_auto_run|test_album_loop_panel)$" --timeout 900
```

Expected:

- `core.mg4237_key_flip_recheck`: prints the before/after estimates and shares of the flip edit, `kept_estimate_flipped`
  with a warning under `scale_share_v2`, `broken` with the hint under `estimate_v1` and by default (byte-identical records); the share-lowering and declared-key edits are broken; the
  undeclared-key song is broken; the planted old rule fails the acceptance; ends `mg4237_key_flip_recheck_check: OK`.
- `cli.mg4237_key_flip_auto_run`: with `--key-recheck scale-share-v2` the mock-script run's re-check step has reason
  `kept`, a warning and `key_check`; with `--key-recheck estimate-v1` it has `orch.recheck.broken` naming `brief.key`; for
  run, revise (key_flip/flip.mgl, revise-ops.json) and album (key_flip/album.json, album.scripts.json) the answer without the
  option equals estimate-v1's on copies of one project, and standard error names the option; pass
  `-DOLD_WS=<studio binary built before MG-4237>` to the test to compare the answers with that binary too; `--key-recheck maybe` exits 2;
  ends `mg4237_key_flip_auto_run: OK`.
- `test_album_loop_panel`, slot `keyFlipIsKeptAsInThisWindow`: with the options the window gave its run, no repair of the
  key-flip script is refused only for the key; under `estimate_v1` at least one is. With
  C:/GIT/MidiGenesis-tmp/spec-handover/planted-4237-window-old-rule.patch applied the slot fails.

Related tests that must stay green: `core.r6_recheck_gate`, `backlog.r8_368.ac01`,
`backlog.cap_0550.ac01_re_check_whole_song_after_local_repa`, the auto CLI suite (`cli.auto_.*`) and the E29 trace oracle
test registered from tests/cli/studio/analyze_outputs/auto_trace_cli.cmake.
