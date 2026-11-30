# Quickstart: validate MG-236

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_arpeggio_extensions|test_catalog|cli.catalog" --output-on-failure
```

Expected: generic rules and each order/duration property hold over 6 x 5 seeds x 5 contexts; each property fails for
the other strategies and all eight `arp_*`; order-aware cosine < 0.98 for every pair involving a new strategy; typed
errors; `220 strategies`; baseline unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-236/`. See [contracts/arpeggio-extensions-api.md](contracts/arpeggio-extensions-api.md).
