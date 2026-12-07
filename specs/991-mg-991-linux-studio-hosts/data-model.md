# Data Model: MG-991

- **Pin line** (tests/r7/linux_qt/host-pins.txt): `<id> <platform> <sha256> <binary> <args...>`; `platform` is `all` or
  `windows` (all current pins are `windows`; the catalogs are content-checked, not pinned); `<binary>` is a target name (midigenesis, midigenesis_ws, midigenesis_studio_core); commands run with the dev
  fixture directory as working directory, so fixture paths are relative and the output carries no checkout path. Lines starting with `#` are comments.
- **Host block** (bench `environment.host`): `cpu` (string, "unknown" if unreadable), `logical_processors` (int, 0 if
  unreadable), `ram_bytes` (int, 0), `os` (string, "unknown"); `peak_working_set_bytes` (int, 0 if unreadable).
