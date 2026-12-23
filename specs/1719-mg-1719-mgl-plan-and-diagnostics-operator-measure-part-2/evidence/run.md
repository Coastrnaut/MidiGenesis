# MG-1719 evidence (slot-6, 2026-12-22)

- Before (README at the previous commit): `backlog.cap_0262.ac02: the README and the usage differ, line 2 differs:
  usage '    --value-ranges lists numbers ...' / README 'midigenesis mgl format PLAN ...'` (fails as required).
- docs/mgl/README.md `### Commands` block replaced by the 39 usage lines without their two-space indent (prose below
  unchanged; src/cli/mgl_cli.cpp unchanged).
- After: `backlog.cap_0262.ac02: OK (39 usage lines equal the README block; planted difference at line 5 reported)`.
- SC-003: 21 subcommands (validate, format, diff, compile, inspect, revision, patch, decompile, import, schema, examples,
  coverage, grammar, fuzz, registers, contrast, effects, spec, fill, fix-preview, scaffold) in the block.
