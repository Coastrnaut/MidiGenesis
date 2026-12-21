# Data model: MG-1734

- **Launch plan line**: `<expected exit>\t<program>[\t<argument>...]`, printed by `mg_repo_check check-package <root>
  --launch-plan [--no-gui]` when the static checks pass. Required lines: `0\tmidigenesis.exe\t--version`,
  `0\tmidigenesis_studio.exe\t--smoke-test` (absent with `--no-gui`).
- **Start log line** (stand-in, `MG_STANDIN_LOG`): `<program without .exe>\t<arguments joined by spaces>\t<PATH>`.
  Valid when PATH splits into exactly 3 entries and the first equals the package bin folder (case-insensitive).
- **Check result**: exit 0 with `problems: 0`, or exit 1 with `FAIL: <program> <args> exited <code>: <stderr>`.
