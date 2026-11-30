# Quickstart: MG-277

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_mutation_catalog|test_evolution|test_campaign|core.standalone" --output-on-failure
```

Expected: catalog size 66 (>= 50, every family >= 5); every operator deterministic per seed, postcondition
holds, full lock -> `mutation.locked` with the composition unchanged, partial locks preserved; typed errors
for unknown id, bad target, missing material; round-1 evolution tests unchanged. See
[data-model.md](data-model.md) and [contracts/mutation-api.md](contracts/mutation-api.md).
