# Quickstart: MG-4870

After a build: `ctest -R "^(core.output_files|core.option_number|cli.output_never_input|cli.song_folder_spellings|cli.option_numbers.*)$"`.

By hand: `midigenesis_ws compose SONG --tempo 120,5` exits 2 and names `--tempo`; `midigenesis mgl registers p.mgl --out LINK-TO-p.mgl` exits 5
and p.mgl keeps its bytes.
