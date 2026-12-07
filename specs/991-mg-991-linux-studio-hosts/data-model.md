# Data Model: MG-991

- **Pin line** (tests/r7/linux_qt/host-pins.txt): `<id> <platform> <sha256> <binary> <args...>`; `platform` is `all` or
  `windows`; `<binary>` is a target name (midigenesis, midigenesis_ws, midigenesis_studio_core); `@FIXTURES@` in the args
  is replaced by the dev fixture directory. Lines starting with `#` are comments.
- **Host block** (bench `environment.host`): `cpu` (string, "unknown" if unreadable), `logical_processors` (int, 0 if
  unreadable), `ram_bytes` (int, 0), `os` (string, "unknown"); `peak_working_set_bytes` (int, 0 if unreadable).
