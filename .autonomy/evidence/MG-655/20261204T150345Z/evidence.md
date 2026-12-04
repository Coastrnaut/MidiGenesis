# MG-655 (R6-029) evidence after re-merging main

Revision: `22c11cd10dd5533035d56d1b44032ea68759a240`. Registrations moved to tests/workspace/CMakeLists.txt. Core-release: skipped (B6).

| Log | Command | Exit | Result | sha256 |
|---|---|---|---|---|
| count.log | `ctest --preset windows-msvc-release -N -R "^(core[.]r6_section_lock_notes|core[.]r6_declared_scope)$"` | 0 | Total Tests: 2 | `584f4abe7e31877fa0330e3bb5b63c12274b91001da485f4041fbb2daef9d1df` |
| all-list.log | `ctest --preset windows-msvc-release -N` | 0 | Total Tests: 1222, no duplicate test names | `fb9df7adc21351ea613a857fdd5a3ee67f36179b17236a1c1f1d8ebf7e4b9104` |
| named.log | `ctest --preset windows-msvc-release -R "^(core[.]r6_section_lock_notes|core[.]r6_declared_scope)$" -V` | 0 | 2/2 passed | `5910b8ec099abc7a85d34686b00ca30a5225ca0a75db632c2b926109546947b9` |
| build.log | `cmake --build --preset windows-msvc-release -j 8 (below-normal, after re-merging main with the per-area test split)` | 0 | build ok | `933141455f30840656491b2a0e0fe222e60889bbdfc67a0822661fc9d9674f81` |
| full.log | `ctest --preset windows-msvc-release -j 8 (below-normal)` | 8 | 1221/1222 passed; core.project_large_import failed under load | `e40d498e04978a4182f5058b0c44ba4b08edc197546f414eca0d961bdcfb4e33` |
| rerun.log | `ctest --preset windows-msvc-release -R "^core[.]project_large_import$"` | 0 | rerun alone 1/1 passed | `be25f8f26b713fff7bcca060c99c248dde27653743745cd38b65b8f9b3304cf3` |
