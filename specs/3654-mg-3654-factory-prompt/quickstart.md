# Quickstart: MG-3654

1. `midigenesis factory brief --profile funk --seed 7 --out b.json`
2. `midigenesis factory sheets`: six lines.
3. `midigenesis factory prompt --sheet funk-chart3@1 --brief b.json --out-dir p1`: the manifest is printed, and p1 holds three files.
4. Run the same command with `--out-dir p2`: the two folders are byte-identical.
5. Run it with `--sheet funk-legacy@1`: only `sheet_parts`, `sheet`, `system` and `user` change; `generated` is the same.
6. `ctest -R "factory_prompt"`: core.factory_prompt and cli.factory_prompt pass.
