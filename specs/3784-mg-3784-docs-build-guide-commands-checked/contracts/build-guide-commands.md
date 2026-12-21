# Contract: mg_repo_check build-guide-commands (MG-3784)

```text
mg_repo_check build-guide-commands [--root DIR] [--guide FILE] [--self-test]
```

- Reads `--guide` (default `docs/guides/build.md`), `CMakePresets.json` and the `CMakeLists.txt` and `*.cmake` files
  under the root (`build/`, `.git/`, `out/` and `.claude/` are skipped). Starts no process.
- Exit 0 and the line `build guide commands: B blocks, C commands, N names checked; 0 defects` when clean.
- Exit 1 with one `DEFECT <guide>:<line> <CLASS> <text>` line per defect:
  - `HOST` block with a build command and no `host=`, or a host other than windows, linux, macos
  - `PRESET` unknown preset, or a preset of another kind (the text names the kind)
  - `TARGET` unknown target
  - `SCRIPT` `-P` file that does not exist
  - `OPTION` `-D` variable that the script (or, without `-P`, the project) never reads
- Exit 2 when the guide or `CMakePresets.json` cannot be read.
- CTest: `docs.build_guide_commands_exist` passes only on the clean summary line with 0 defects.
