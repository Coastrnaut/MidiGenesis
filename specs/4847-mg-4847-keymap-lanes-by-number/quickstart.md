# Quickstart: MG-4847

1. `ctest -R "^analysis\.must_sound_|^regress\.(silent_140|length_141)$"`: all green; `analysis.must_sound_lane_lookup` holds the table of the contract.
2. `ctest -R "sound_parity|silent_keys|industrial_keymap|audibility_guard|^cli\.factory_post$"`: program and scripts agree on every field.
3. By hand: a funk song with `--keymap resources/kit/keymaps/industrial-full5.json` gives `pending` and the reason, and no silent note.

Plants (each turns the named test red, then is taken back): see the table in [spec.md](spec.md); patches in `C:/GIT/MidiGenesis-tmp/w-4837/plants/`.
