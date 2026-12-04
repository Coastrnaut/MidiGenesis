# MG-651 (R6-249) evidence: stable goldens

Revision tested: `36d874b8` (branch feat/mg-651-stable-goldens, main merged at `7ab065e2`: MG-648/653/654/655/659/663/664/665/672 included; MCP goldens regenerated through update_goldens.py after MG-653; earlier runs at `731e3d49`, `d9b0dfa7`, `218d1d61`, `b7cad72f`, `dda3deba` (1232/1234: mcp/cli.r6_promote_merge failed on main itself, fixed upstream by 2569e82e)). Slot build: windows-msvc Release
(feature development only). Offline: no provider, no network, 0 USD.

| Command | Exit | Log | sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -R "<10 named tests>" -j 8` (20 listed: 10 named + 4 mcp.stdio_* structural + 6 fixture setups; 20/20) | 0 | ctest-named.log | 00cb4b9ecc4154b8947a0cccde87bdaa14fff5cd3309c15ffed86e957d3bc330 |
| `ctest --preset windows-msvc-release -j 8` (full Release suite, after merging main `7ab065e2`) | 0 (1242/1242) | ctest-release-full.log | 2df4ad8dfde239d0e0b9f9936def7cbf78c98a338f688e65c3918b72f5efbb13 |
| `ctest -C Release -R "^(test_streaming_claude|core\.project_large_import)$" -j 1` (load failures of the d497da9a run, 1223/1225, rerun alone; not needed for the final run) | 0 (2/2) | ctest-rerun-load.log | 472bbddbe1eb0f4275e364a8e4292a24af7bf5d58b315d0b879043953377b762 |
| `ctest -C Release -R docs\.songwriter_guide_ab` (rerun of the 2 failures after the fix) | 0 | ctest-rerun-ab.log | 1143373de7817c67f35d80355ee8a3f6c36a4cb1b1704e4b028b32b9700e95dd |
| `python -I scripts/repin_cause_check.py --range main..HEAD` | 0 | repin-cause-branch.log | d0bda6e1174f3962b40193ab18883b66f53e3e0a4dda215dcce4f32aa7d8d5ba |
| `python -I scripts/update_goldens.py --check-pins` | 0 | check-pins.log | 54e26d9b0400d25da63a721f81bd017167367f05d5c0482f6dd6be04d80fbe4e |
| `python -I scripts/update_goldens.py --class mcp --reason ...` (MCP golden conversion) | 0 | mcp-conversion-report.json | d2259f555e39b05ca827a2c1650af3202dfc13b90d40aa8d592766c5620fd403 |

- `goldens-report.json` (sha256 63d02aca220e97fefd2149c842a3f0981d40baa0a82c1ff39c89c8c11070cfd3): the update reports (MCP conversion, initial pin manifest,
  manifest after merging the MG-649 sealed holdout) and the determinism fixtures library_v1..v3, corpus.json, oracle.json
  and pre_repair.json: SHA-256 on main 529200f6 equals the branch (all identical).
- Core-release build and tests: skipped (B6, the lead's gate covers).
- Measured: one planted tool addition changes 1 golden line; a planted description edit 1 line; a planted model-reference
  edit 0 golden lines and 1 checked-in file (the header); 39 files / 570 SHA-256 literals classified.
