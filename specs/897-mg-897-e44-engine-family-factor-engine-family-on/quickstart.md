# Quickstart: MG-897

```text
midigenesis_ws studio validity matrix --input tests/r6/boundary_melody/songs/theme_lead.mgl --seed 20261203 --engine-family contrast --json
midigenesis_studio_core studio reproduce --mgl tests/r6/boundary_melody/songs/theme_lead.mgl --seed 20261203 --engine-family primary --json
ctest --preset windows-msvc-release -R "^(core\.r6_engine_family|cli\.r6_engine_family|research\.r6_e44)$"
```

Expected: the result names the family with its cell counts; without the option the output equals the pinned hashes.
