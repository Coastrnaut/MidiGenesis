# Contract: the lenient mode

- Core: `openSong(bytes, path, {.lenient = true})`; the losses are in `OpenedSong::losses`.
- `midigenesis validate FILE.mid --lenient`: one line `loss [code] message` per loss before the warnings; the exit code is that of the song that was read.
- `midigenesis_ws import FILE.mid --into DIR --lenient`: the losses are dropped items of the import. For another source: refused, exit 2.
- Studio: the question `importDamagedBox` with the buttons Open what can be read and Cancel (default and Escape). Cancel gives `import.cancelled`.
