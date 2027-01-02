# Quickstart: MG-4868

After a build: `ctest -R "^(core\.file_sounds_.*|cli\.midi_instruments_kept)$"`.

By hand: import a file whose first track holds all program changes with `midigenesis_ws import FILE.mid --into SONG`, then
`midigenesis_ws export SONG --out back.mid`; back.mid sets the same programs at tick 0. The rules are in
[contracts/sounds-and-ports.md](contracts/sounds-and-ports.md).
