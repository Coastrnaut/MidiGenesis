# MG-863 (R6-287) evidence

Revision: `7ec768d95` (branch feat/mg-863-oracles-part3, main 6ce49a99e merged in 89bc03379). Core-release build and tests:
skipped (B6, the lead's gate covers them). Portable-rule scan: `grep -rnE "windows\.h|<windows|cmd|powershell|_popen|CreateProcess|std::system" tests/oracles/stats/*.cpp tests/oracles/stats/*.h` finds nothing.

| File | Command | Exit | sha256 |
|------|---------|------|--------|
| `red-phase.log` | ctest -R governance.oracle_independence (before configure) and governance.r6_oracle_stats_parity (before mg_oracle_stats is built) | 1 / 1 (expected red) | `f9a770d82535ec29f1d3a95f7fa8879dae2b71047b6c59f22c46d83c2235a478` |
| `build-release-final.raw` | cmake --build --preset windows-msvc-release -j 8 (below normal) after merging main 6ce49a99e | 0 | `9c468bf3c12fd31cf84027bf1457de9fac52064501494e7d07ef576c74bcd7f1` |
| `ctest-count.log` | ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_stats_parity)" | 0 (2 named + 2 fixture setups) | `5c9537382470e95f9694cd062384f29c1c5bad94af72fe2cf511200349f589e5` |
| `ctest-named.log` | ctest -R the 2 named tests + the 7 switched checks (11 with fixture setups) | 0, 11/11 | `fb58870c53233e3f330abae8afd5629728a01f8555fd7428d4eb015e16ecda64` |
| `ctest-release-full.log` | ctest --preset windows-msvc-release -j 8 (below normal) | 0, 1324/1324 | `aa18cd13b7d0f4c4c53e8e26b12caeaccdbc31869602acc87af54d00ace446eb` |
| `ctest-names.diff` | diff of ctest -N names before/after (only governance.r6_oracle_stats_parity added) | - | `5e980fe8e1aead7824cf47fe780f68cc7d53a03e09fa1a568853e2ad78ae53cd` |
| `parity.md` | Python vs C++ verdicts before deletion | - | `b730e31808b6eeb80535caae9afb468ed6580fbfca66048a166a2c55d54a6aab` |
| `oracles-py-remaining.txt` | ls tests/oracles/*.py at the end (the five MG-861 files only) | - | `d5e73dc10f86d749a85f7937ef333aea208c3e4916006e7504517025c8ff693b` |

## Final run after merging main 0c3c4dfa6 (MG-861) in a09587dbd

| File | Command | Exit | Result |
|------|---------|------|--------|
| `configure-final.log` | cmake --preset windows-msvc | 0 | - |
| `build-release-final-merged.raw` | cmake --build --preset windows-msvc-release -j 8 (below normal) | 0 | - |
| `ctest-release-full-merged.log` | ctest --preset windows-msvc-release -j 8 (below normal) | 8 | 1326/1328; test_studio_pages and core.project_large_import failed under load |
| `ctest-rerun-failures.log` | ctest -R "^(test_studio_pages\|core\.project_large_import)$" | 0 | 2/2 pass when run alone (neither test touches this feature's files) |
| `ctest-named-merged.log` | the 2 named tests + the 7 switched checks | 0 | 11/11 |

Conflicts resolved in the merge: tests/oracles/CMakeLists.txt (both registrations kept: governance.r6_oracle_smf_parity, then
the include of tests/oracles/stats/Register.cmake) and tests/mgl/CMakeLists.txt (the old Python block removed; MG-861's
C++ oracle.cli_bundle kept). After the merge tests/oracles holds one .py file, smf_reader_independent.py, which MG-861
kept on purpose because scripts/daw/*_report_compare.py import it. It is not one of this feature's nine files.
- sha256 ctest-release-full-merged.log b35b0b6c52b5ed14f235b4bf7900a2a6cceaf76caf31adb9127939f4f46edb8a
- sha256 ctest-rerun-failures.log c686fb88b16913ebe996ac9c08742552e9cb04580c0d646be24dcb93c523e900
- sha256 ctest-named-merged.log 0955cdabc6a29bc7bfb66a9e9cd1d8f00b486d2710725be4a6f0f6183f4bf404
- sha256 build-release-final-merged.raw d10bc76d751e68b641eba6f28c59534954d200f9b84af993646bec9eab9a5040
- sha256 parity.md b730e31808b6eeb80535caae9afb468ed6580fbfca66048a166a2c55d54a6aab
