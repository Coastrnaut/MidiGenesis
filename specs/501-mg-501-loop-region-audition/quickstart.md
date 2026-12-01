# Quickstart: MG-501 Loop region audition

```powershell
cmake --build --preset windows-msvc-release -j 16 --target loop_region_check test_loop_region_audition test_ab_audition
ctest --preset windows-msvc-release -R "core.loop_region|test_loop_region_audition|test_ab_audition" -j 16
cmake --build --preset windows-msvc-core-release -j 16 --target loop_region_check
ctest --preset windows-msvc-core-release -R core.loop_region
```

Expected: `loop_region_check: OK` printing "Loop bars 9-10 with 1 bar(s) before and 1 after: bars 8-11, 14.000-23.333 s
(ticks 13440-20640)"; the Qt test passes offscreen with logical playback. See [contract](contracts/loop-region.md).
