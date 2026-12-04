# MG-651 (R6-249) evidence: stable goldens

Revision tested: `218d1d61` (branch feat/mg-651-stable-goldens, main merged at `8dd35a51` (then the ledger-only main commit `1761cd28` merged after the run, no code change); earlier runs at `731e3d49` and `d9b0dfa7`). Slot build: windows-msvc Release
(feature development only). Offline: no provider, no network, 0 USD.

| Command | Exit | Log | sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -R "<10 named tests>" -j 8` (16 listed: 10 named + 6 fixture setups) | 0 | ctest-named.log | 8ae17a339bba2d32f667bb89a6bfd5b17b886e80a32e4e365b2e7d9cfd442018 |
| `ctest --preset windows-msvc-release -j 8` (full Release suite, after merging main `8dd35a51`) | 0 (1218/1218) | ctest-release-full.log | 94ef6a8e93644088358bbe6c3312a464dbbb7dd837bb9772b30c2348fe8bddd4 |
| `ctest -C Release -R "^(test_professional_mode|ux\.studio2_first_song)$" -j 1` (load failures of the previous run at d9b0dfa7, 1212/1214, rerun alone) | 0 (2/2) | ctest-rerun-load.log | 5ee8deb9ed809dca1f877fa8cfa17f0a6b65fa07c3c8c2f0195cc0b1bdccd0f8 |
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
