# Quickstart: MG-4140

1. After the gate: build `mg_core_tests midigenesis` (and the MCP library) through the build token.
2. Run the CTest regex of [tasks.md](tasks.md).
3. By hand: `midigenesis lanes export tests/fixtures/lanes/pressure-kick.mgl --layout my.json --out k.mid` with a layout that maps 36=24 on the kick lane; the key pressure is on key 24 ([contract](contracts/lane-pressure.md)).
