# Quickstart: MG-4458

Build `midigenesis_ws` (after gate 6, through the build token), then:

```
ctest --preset agent-ninja-release -R "^workspace\.album_cli$" -V --timeout 900
```

| Case | Expect |
|------|--------|
| ALB-074 | first run killed at the move pause; second run: "is put back", `restored_folder`, T holds the old bytes |
| ALB-075 | two `.mgold-` and no T: both named in `leftover_folders`, both unchanged, T written new |
| ALB-076 | a `.mgtmp-` beside T: named and unchanged after `--overwrite` |
| ALB-085 | no T, one whole set-aside copy in which a person changed a file: not put back, named, unchanged; T written new |
| ALB-077 | second export while the first waits at its pause: `ws.cli.busy`, nothing written |
