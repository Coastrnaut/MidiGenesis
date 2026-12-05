# MG-846 (R6-270) evidence summary

Revision: 7ec057bd6 (branch feat/mg-846-checks-ux-glossary, main merged at d5258503f). Logs are copied from out/mg846/ to
logs/ beside this file (byte-identical; sha256 of each log as written). Core presets: skipped (B6, the lead's gate covers).

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Configure | `cmake --preset windows-msvc` | 0 | logs/configure-final.log | 4af26cca3b4303f6beef086e80458849d4397b697441ed0904666a470972d3b6 |
| Release build | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | logs/build-release-final.log | f3f18a1ce9d250eec2f11943ec45db7d33828254dca48372351c3fbdd2655e63 |
| Named tests | `ctest --preset windows-msvc-release -R "^(...8 names...)$" -j 8` | 0 (8/8) | logs/named.log | 53a9abd1bcc5299c8d739800148754bca94fa2ba902dac8f691beda6ad541e4e |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 (1327/1328) | logs/ctest-release-full.log | c58276d8d02b5a2d8b14a359b4e303f02a151af9f921ed06901e84220492f0c6 |
| Rerun alone | `ctest --preset windows-msvc-release -R "^core\.project_large_import$"` | 0 (1/1) | logs/rerun-large-import.log | 5d0ec66825a6e49049d790b44787dd8f9d2cd35ba76c9f6c26e4ab8c4fae03d5 |

- Full suite: 1327/1328 under load; the one failure, core.project_large_import (large-file temp writes, not touched by this
  feature), passes alone, so 1328/1328 with the rerun.
- Count check: the section regex as written (unanchored) lists 11 tests (it also matches ux.glossary_negative,
  ux.trust_language_negative, ux.task_analysis_negative); anchored with `$` it lists exactly the 8 named tests, all pass.
- ctest -N names: 1328 before and after, ctest-names.diff empty. git ls-files lists none of the 8 deleted files
  (ls-files.txt). Portability scan: 0 matches (portability.txt). Parity: 98/98 cases equal (parity.md, r6-270.json).
- Checklists: `grep -c "\- \[ \]"` = 0 for checklists/requirements.md and checklists/build.md.
