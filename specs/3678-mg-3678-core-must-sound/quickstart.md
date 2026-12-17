# Quickstart: MG-3678

1. Build Release (agent-ninja-release through the build token).
2. `ctest --preset agent-ninja-release -R "^(core\.must_sound|cli\.sound_check|cli\.sound_parity|cli\.factory_post)$"`.
3. By hand: `midigenesis_studio_core studio sound check cand.mid --parent parent.mid --original o.mid --keymap kit.json
   --json` prints mg.sound.check/1 with the keymap hash; without --keymap the status is pending.
4. Credited steps (local, private files): run `python -I scripts/experiments/review/tests/sound_parity_test.py BIN
   --steps DIR` and copy the printed summary (counts and hashes) into `credited-parity.md`.
