# Quickstart: MG-1405

1. Build `mg_core_tests midigenesis` through the build token.
2. `midigenesis generate --prompt "a slow lofi hip hop beat" --seed 1 --out s.mid` prints
   `prompt tempo: 60 BPM (tempo word "slow": the 60-80 BPM range, preset lofi_hiphop 60-84 BPM)`.
3. `ctest --preset agent-ninja-release -R "^(core\.brief\.tempo_words|cli\.prompt_fields\.)"` passes.
