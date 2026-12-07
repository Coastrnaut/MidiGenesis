# Quickstart (MG-918)

```text
build/windows-msvc-ninja/Release/midigenesis_studio_core studio mgl ablate --input tests/fixtures/mgl/compile/reference.mgl --kind flat --out flat.mgl --json
build/windows-msvc-ninja/Release/midigenesis_studio_core studio plan set --input tests/fixtures/mgl/compile/reference.mgl --param energy --value 0.3 --probe --out e.mgl --json
ctest --preset agent-ninja-release -R "^(core\.r7_mgl_ablate|cli\.r7_mgl_ablate|core\.r7_plan_set|cli\.r7_plan_set)$"
```

Expected: status `ablated` with sections_after 1 for flat; plan set lists the changed SECTION lines; the four tests pass.
Contract: [contracts/plan-rewrite-cli.md](contracts/plan-rewrite-cli.md).
