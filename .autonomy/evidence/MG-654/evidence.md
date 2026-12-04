# MG-654 (R6-025) evidence: CLI and MCP promote and merge

Source revision (code under test): `957f212705679f646adc01f5a029f836ce5d542b` (merge of main d497da9a, MG-652 per-area test lists).

| Step | Command | Exit | Log | sha256 (16) |
|---|---|---|---|---|
| configure | `cmake --preset windows-msvc` | 0 | `logs/configure.log` | ed364ad0af65866e |
| build-release | `cmake --build --preset windows-msvc-release -j 8 (below normal)` | 0 | `logs/build-release.log` | 0f826e695e651442 |
| named-tests | `ctest --preset windows-msvc-release -j 8 -R ^(cli.r6_ws_promote_merge|mcp.r6_promote_merge|governance.architecture|governance.r6_test_lists_per_area)$ (below normal)` | 0 | `logs/named-tests.log` | ce4e211d09835b36 |
| full-release-ctest | `ctest --preset windows-msvc-release -j 8 (below normal)` | 0 | `logs/full-release-ctest.log` | c00cec7efe233ac7 |
| cli-transcript | `python -I .autonomy/evidence/MG-654/cli_transcript.py <Release midigenesis_ws.exe> tests/fixtures/mgl/arrangement/five_minute.mgl <scratch dir> cli-transcript.txt` | 0 | `cli-transcript.txt` | 9dfb7a44e03542aa |

- Test-count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"` reports Total Tests: 2.
- Named tests: cli.r6_ws_promote_merge, mcp.r6_promote_merge, governance.architecture, governance.r6_test_lists_per_area: 4/4 passed.
- Full Release ctest: 1222/1222 passed on the first run; no load-related reruns were needed.
- Core release build and tests: skipped (B6, gate covers).
- CLI transcript (real midigenesis_ws, offline fixture): merge preview, apply with the previewed token (exit 0, new revision
  committed as "Merge from idea"), stale apply after main moved refused with ws.service.stale (exit 7), both-changed
  conflict refused with ws.merge.conflicts (exit 7), history. No provider, no credentials, paths replaced by placeholders.
- Owner decision (option a): `src/cli_ws/mcp_main.cpp` is on the allow list of consent-grant-user-sites-only with a note;
  the grant is made only from the person's own `--grant-merge BRANCH` launch flag and is not a provider consent grant.
