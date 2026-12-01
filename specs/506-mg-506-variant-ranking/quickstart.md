# Quickstart: MG-506 Variant ranking

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.variant_ranking|test_variant_ranking_panel|core.ranking"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.variant_ranking
```

Expected: `variant_ranking_check: OK`; the panel test passes offscreen. See [contracts/variant-ranking.md](contracts/variant-ranking.md).
