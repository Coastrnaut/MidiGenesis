# Quickstart (validation)

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.r6_update_goldens_report|governance\.r6_repin_cause|governance\.lab_bin_drop|governance\.r6_repo_check_batch_parity)"   # Total Tests: 4
ctest --preset windows-msvc-release -R "^(governance\.r6_(update_goldens_report|pin_manifest|mcp_interop_structural|repin_cause|model_ref_single_source|repo_check_batch_parity)|governance\.lab_bin_drop)$" -j 8
cmake -DCHECK_PINS=ON -P cmake/goldens_update.cmake                       # pins: OK ...
cmake -DREASON="parity check" -DCLASS=mcp,pins -P cmake/goldens_update.cmake   # on a clean tree: 0 changed
cmake -DRANGE=HEAD~20..HEAD -P cmake/repin_cause.cmake
cmake -DDRY_RUN=ON -P cmake/lab_bin_drop.cmake
git ls-files scripts/update_goldens.py scripts/repin_cause_check.py scripts/lab_bin_drop.py tests/r6/goldens/*.py tests/scripts/test_lab_bin_drop.py   # empty
```
