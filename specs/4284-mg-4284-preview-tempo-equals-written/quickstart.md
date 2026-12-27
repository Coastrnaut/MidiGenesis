# Quickstart: MG-4284

1. Configure again (a test is new), then build `midigenesis` and `mg_core_tests` with the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "mg4284|mg3329|core\.brief\.tempo_words"`.
3. By hand: `midigenesis generate --prompt "slow trance" --read-back` and `midigenesis generate --prompt "slow trance" --out a.mid`. Both say 80 BPM.
4. Planted fault: apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4284-preview-old-route.patch`, build again. `cli.mg4284.preview_tempo_equals_file`
   must fail. Then take the patch back.
5. The lines: [contracts/tempo-line.md](contracts/tempo-line.md).
