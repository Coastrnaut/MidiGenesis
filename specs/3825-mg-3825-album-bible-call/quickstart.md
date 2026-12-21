# Quickstart: Album bible call

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "r8_326.ac02"`: passes.
3. By hand, with a mock script FILE: `studio album bible --project P --prompt "darker" --provider mock:FILE` shows the text and a code.
   Record consent (`studio consent record --scope mock --i-agree`) and a budget (`studio budget set`), then repeat the command with
   `--approval CODE`. `studio album opinion` works the same way. See [the contract](contracts/album-bible-call.md).

Planted faults: see `evidence/planted.md`.
