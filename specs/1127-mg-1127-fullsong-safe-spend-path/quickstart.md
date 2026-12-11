# Quickstart: FS-A fullsong safe spend path

All runs below are mock or dry runs; none reads a key file or sends a paid request.

Build (slot): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`.

Tests (one regex per call through the test pool):

| Test | Proves |
|---|---|
| `fullsong.fsa_mock_route` | US1: five window scripts, both variants, spy 0 |
| `fullsong.fsa_dry_run_w` | US2: real-input W per cell, hand arithmetic, T >= P, spy 0 |
| `fullsong.fsa_song_cap` | US3: song cap 1 send then `real.song_cap`; credit gate 0 sends; start refusals |
| `fullsong.fsa_strict_options` | US4: bad-value table exit 2, recorded values accepted, `--key-file` refused |
| `fullsong.fsa_resume_identity` | US5: no resend of the uncertain request (both variants); defaults-identity golden |

Regression: `test_real_validation_authz`, `test_real_validation_budget`, `test_real_validation_leaks`, `^gen\.`,
`^(governance|docs)\.`.

Golden capture (once, before the code change): `MG1127_WRITE_GOLDEN=1` with `fullsong.fsa_resume_identity` writes
`tests/fixtures/mg1127/defaults-identity.json`.

## Results

Run on 918e033e0 (branch feat/mg-1127-1133-gen after merging origin/main a35166616+), agent-ninja-release, test pool, -j 8:
- fullsong.fs (fsa_ + fsb_): 9/9 pass
- ^gen\.: 6/6 pass (gen.serialized_caps case (d) now uses --request-bytes; see MG-1133 plan divergence note)
- ^cli\.: 335/335 pass
- real_validation: 4/4 pass; authz: 1/1 pass
- ^docs\.: 49/49 pass
- ^governance\.: 412/413; the only failure is governance.r6_evidence_build_record (EBR-007), a known freeze-input check unrelated to this feature; 2 skipped (r6_corpus_census, r6_critique_stored_corpus)
