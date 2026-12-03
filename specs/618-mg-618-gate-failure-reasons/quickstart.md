# Quickstart: gate failure reasons

Prereq: Release build in the slot (`cmake --build --preset windows-msvc-release -j 16`).

1. Core: `ctest --preset windows-msvc-release -R "core.gate_reasons"` → `gate_reasons_check: OK`.
2. MGL compile (D1 bass, PROGRAM 38):
   `midigenesis mgl compile tests/fixtures/mgl/gate/bass_d1.mgl --out out.mid --project out.mgproj`
   → `gate: fail` and a reason naming `synth_bass range E1..G4 (28..67, from PROGRAM 38); REGISTER D1..D3`.
3. `midigenesis analyze out.mgproj` → `"hardGatePassed": false` and `hardGateReasons`.
4. E1 variant (`bass_e1.mgl`) → no `gate: fail`; analyze reports `"hardGatePassed": true` and no reasons list.
5. MCP: `ctest --preset windows-msvc-release -R "mcp\.(evaluation|stdio)"` → all range errors listed with `track_index`.
All CTest names: `ctest -R "gate_reasons|mgl_gate|mcp"`.
