# Quickstart: MG-3351

From the slot root, after a build of `mg_core_tests`:

```
ctest --test-dir build/windows-msvc-ninja/Release -N -R "^(core|mcp)\.protected_track_mix$"
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --test-dir build/windows-msvc-ninja/Release -C Release -j 8 --timeout 900 -R "<plan regex>"
```

Expected: both programs print "protected_track_mix_check: OK"; with each `MG_PLANT` mode the program exits non-zero.
