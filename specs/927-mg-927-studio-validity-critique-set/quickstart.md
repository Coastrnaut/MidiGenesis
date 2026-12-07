# Quickstart: MG-927

From the slot root, after an agent Release build (through the build token):

1. `build/windows-msvc-ninja/Release/bin/midigenesis_ws studio validity critique-set write --facts tests/r6/critique/validation_set/facts.json --templates scripts/experiments/critique_templates.json --out <empty dir> --json`
   Expect outcome written, statements 600, and the three files equal (sha256) to tests/r6/critique/validation_set.
2. `... studio validity critique-set check --set tests/r6/critique/validation_set --templates scripts/experiments/critique_templates.json --json`
   Expect outcome matches, problems [].
3. `ctest --preset agent-ninja-release -R "^(core\.r7_critique_set|cli\.r7_critique_set|governance\.r7_generator_independence)$"`
