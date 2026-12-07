# Quickstart: mg_evidence skeleton (MG-906)

From the slot root, with the agent Ninja build:

1. Build: `cmake --build --preset agent-ninja-release --target mg_evidence` (through the build token wrapper).
2. `build/windows-msvc-ninja/Release/mg_evidence.exe --help --json` lists `canon` (and later commands); run twice and
   compare bytes.
3. `mg_evidence canon tests/evidence/skeleton/input/floats.json --form pretty` equals
   tests/evidence/skeleton/expected/floats.pretty.json.
4. `ctest --preset agent-ninja-release -R "^(evidence\.r7_skeleton|governance\.r7_evidence_no_qt)$"` passes 2/2.
