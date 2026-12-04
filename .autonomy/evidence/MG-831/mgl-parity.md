# MG-831 (R6-255) evidence: one MGL validation for CLI and MCP, and a sounding PICKUP

Closes RP-178 F4-01 (MCP mgl.validate said ok for plans the CLI refuses) and F4-04 (PICKUP silent; the model-reference
pickup_melody example played its pickup note on the downbeat). Also adds the CLI fix hint to MCP diagnostics (F4-06).
Branch `feat/mg-831-mgl-validate-pickup`, revision of the final runs: 68f9526bf3edce9041b802d7c6e09f7a13464eb5 (main
fecadfad merged). Offline: no network, no provider, 0 USD. No credentials or personal data in these files.

## Runs

| step | command | exit | log | sha256 |
|---|---|---|---|---|
| test-first (before the fix) | `ctest --preset windows-msvc-release -R "^(unit\.r6_mcp_validate_matches_cli\|core\.r6_mgl_pickup_sounds\|docs\.r6_model_reference_pickup)" -j 3` | 8 (3/3 failed: huge_sections ok:true vs CLI exit 5, hints missing, ws host, no pickup note, reference without PATCH) | test-first-before-fix.log | 8b478cfd8a70770b5081f56040eb8069511f8ef13100a97e68fa34e74e1210cc |
| count check | `ctest --preset windows-msvc-release -N -R "^(unit\.r6_mcp_validate_matches_cli\|core\.r6_mgl_pickup_sounds\|docs\.r6_model_reference_pickup)"` | 0 (Total Tests: 3) | count-check.log | 6c3e1b5b21930e82c203fb388462e857901ab7b4139cb60802bc7ce886573f14 |
| named tests | `R6RX=... ctest --preset windows-msvc-release -R %R6RX% -j 8 -V` (below-normal) | 0 (3/3) | named-tests.log | 1590d4f4ec47ff81224253e077166770fd6281d42fea98020c5a7715f801cff6 |
| full Release suite, first pass (before fixing the 4 suites the change touched) | `ctest --preset windows-msvc-release -j 8` | 8 (1285/1289; test_mgl_corpus, core.songwriter_guide, docs.song_album_guide_mg640, docs.song_album_guide_negative) | ctest-full-run1.log | 82878a3ab6e72859c5367e543e0c8f22f21548298e2fbe7e0337404bce4592c1 |
| full Release suite after the final `git merge main` | `ctest --preset windows-msvc-release -j 8` (below-normal) | 0 (1292/1292) | ctest-full-final.log | 52022bdf3a0f61aff79a2c0b588ddb7c77254170f21efb77e05808be30440247 |
| goldens, first | `python -I scripts/update_goldens.py --reason "MG-831 ... mgl.validate runs the same checks ... hint" --class mcp,pins` | 0 (5 changed) | goldens-report.json | d6d05d70a03b8332a49edb79ed4812fbeada37fd376be7cf6867b93efc52bf85 |
| goldens, after the reference edit | `python -I scripts/update_goldens.py --reason "MG-831 ... model reference text changed" --class mcp,pins` | 0 (2 changed) | goldens-report-2.json | 86df2571f521a39d1bd9c3525be80b4e5566df33e1f25d088f4ddaba06665f6b |

Core-release build and tests: skipped (B6, the lead's gate covers them). Debug: not built.

## Parity result

`r6_mcp_validate_parity: OK sources=75 corpus=60 guide=14 hosts=2 compared=142`: 60 RP-178 area-4 plans
(tests/r6/mgl_parity/corpus, sha256 in SOURCES.md), 14 guide examples (grammar.md, model-reference.md, morning_canon.mgl),
1 generated oversize source; both `midigenesis_mcp` and `midigenesis_ws_mcp` (offscreen, song workspace from
`midigenesis_ws create`). For the 71 carriable sources per host: MCP ok == (CLI exit == 0) and the formatted diagnostics
(line, column, severity, code, message, hint) are identical. Empty and oversize sources are refused by the input schema;
invalid-UTF-8 files (utf16.mgl, junk_binary.mgl) are answered ok:false; the CLI exits non-zero on all three file cases.
F4-01 case `huge_sections.mgl`: CLI exit 5, MCP ok:false, error `mgl.arr.too_many_tracks`.

## Pickup result

`r6_mgl_pickup_sounds: OK`, `r6_model_reference_pickup: OK`. The pickup_melody example now writes
`PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4 LENGTH 1/4 }` and a four-bar theme from the downbeat; compiled at seeds
1, 7, 42 its first note (F4) starts at tick 0 of the 480-tick pickup. `mgl validate --lint` of the example shows no theme
finding (only the pre-existing `lint.register.missing` on the PAD engine, RP-178 F4-15).

## Changed goldens and pins (each with the reason above)

- tests/fixtures/mcp/interop/tools.catalog.txt (mgl.validate, mgl.format), legacy_2025-11-25.expected.jsonl,
  noise.expected.jsonl, resources_2026-07-28.expected.jsonl
- tests/fixtures/pins-manifest.json (examples.h count 4; new input rule and entry for tests/r6/mgl_parity/SOURCES.md)
- include/midigenesis/mgl/examples.h kModelReferenceSha256 3df81414... -> 15eb37c4... (history kept in the comment)
- docs/mgl/model-reference.md, docs/mgl/coverage-matrix.md, docs/guides/song-and-album.md (generated reference blocks)
- tests/core_standalone/songwriter_guide_check.cpp: planner prompt v3 budget 13300 -> 13600 bytes (+289 bytes of reference)
- tests/unit/test_mgl_corpus.cpp: ex07_pickup allowed exactly one mgl.compile.pickup_empty (its pinned MIDI unchanged)

## Final merge of main

main 3c1dc792 merged afterwards (ledger and evidence of gate N, tests/qt/CMakeLists.txt RUN_SERIAL for test_sandbox; no source
change; the earlier commit message named fed79d96 by mistake). Re-configured; `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` exit 0 (169/169),
governance-docs-after-final-merge.log sha256 530588e5747f0de6cc142f7b2641af2439808e2cb2ff579af9ec1187bb5ebe06. The full-suite result above (1292/1292) stands for the source tree.

## Final merge of main fed79d96 (MG-828)

main fed79d96 merged at 545604317132278266c7a30a4ae96d4bd45adc57 (clean merge, MG-828 start-screen connection files only). Re-configured, Release build,
full `ctest --preset windows-msvc-release -j 8` (below-normal): 1293/1295, failures core.workspace_writer_standalone and
test_ai_connection_e2e (load; neither touches MGL or MCP), ctest-full-final2.log sha256 6239bc0061ce94c1db9dbcef50a16fb1022ac17576cec9656cd6fac25373b68a. Both rerun alone
(`-j 1`): 2/2 passed, ctest-rerun-alone.log sha256 9bd736ab318ec4370f95574412adab31a9288c51c6b0bd823d9b38f69aa879a1.
