# MG-724 (R6-166) evidence

Revision (tested tree): 6f2f6637fd3ed0c2a0d4752c6e024c910b3d8e54 (main merged at f9c0868705c95ad6788fc48ddca88ff3f6eb3ad7)

| Log | Command | Exit | sha256 |
|---|---|---|---|
| red-phase.log | ctest --preset windows-msvc-release -R <3 named> --output-on-failure (stub table, before implementation) | 8 (3 failed, expected) | bf7a954baa139aeadc50eea76145de4e88976a9981837b5f47e808acd03c43e0 |
| count-check.log | ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_grammar_export\|core\.r6_mgl_grammar_conformance\|governance\.r6_mgl_grammar_fresh)" (Total Tests: 3) | 0 | 6c0a123a6f1f30a18f0da1911de92f745241db119313db55b075f451273deb28 |
| named-tests.log | ctest --preset windows-msvc-release -R <3 named> -j 8 -V --timeout 900 (3/3 passed) | 0 | 4926bb8ca4a969a86768a423323b9be31fa3abc16718f85261dc92cfb7ce1bfa |
| conformance.log | core.r6_mgl_grammar_conformance result line (deliverable evidence) | 0 | 1213751581bf8f317ee8f6c0177a205d9ad2aaee51726dc0877f8738a2d97b27 |
| full-release-ctest.log | build_token -- ctest --preset windows-msvc-release -j 8 --timeout 900 (1324/1327 passed, 2 skipped as not-run XSD tests counted by ctest as passed; 3 load-related failures) | 0 (token wrapper; 3 failures listed in the log) | de972565088285e824bffa2f3a4124c1f376dd72f5ee222207418f94de20a6f9 |
| full-release-rerun.log | ctest -R the 3 load-related tests alone (3/3 passed) | 0 | b6c8fe0079b56ecaf227cbf78a29ba6f5b6f9baca68e5e42db837e009ae78fb9 |

Core-release build and tests: skipped in the slot (lead override B6; the batch gate covers them).
Offline: no provider call, 0 USD. User home paths redacted to %USERPROFILE%.
