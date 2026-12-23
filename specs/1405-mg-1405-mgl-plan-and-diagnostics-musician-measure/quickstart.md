# Quickstart: MG-1405

1. Build `mg_core_tests midigenesis` through the build token.
2. `midigenesis generate --prompt "a slow lofi hip hop beat" --seed 1 --out s.mid` prints
   `prompt tempo: 60 BPM (tempo word "slow": the 60-80 BPM range, preset lofi_hiphop 60-84 BPM)`.
3. `studio lab arm --arm P-text --prompt "a slow lofi hip hop beat" --seed 1 --json` shows manifest
   `tempo_words: "ranges"`; a stored manifest without the field re-run through `armRequestFromManifest` gives the
   recorded bytes (core.brief.tempo_words).
4. `ctest --preset agent-ninja-release -R "^(core\.brief\.tempo_words|cli\.prompt_fields\.|cli\.r6_studio_lab_commands$)"` passes.
