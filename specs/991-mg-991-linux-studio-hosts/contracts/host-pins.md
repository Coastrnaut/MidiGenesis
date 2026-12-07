# Contract: cli.r7_linux_hosts

Inputs: `-DMG -DWS -DCORE -DMCP` (binaries), `-DPINS` (pins file), `-DFIXTURES`, `-DWORK`.

1. For every pin whose platform is `all`, or `windows` on a Windows host: run the command with standard output to a
   file; exit code 0 required; SHA-256 of the file must equal the pin. A mismatch fails with
   `pin <id> differs: <command> got <hash> want <hash>`.
1a. Catalogs (every platform): `midigenesis_studio_core` and `midigenesis_ws` `studio --help --json` exit 0, are over
   1000 bytes and contain no CR, no `.exe`, no drive-letter path and no `/home/`, `/tmp/`, `/usr/` path; the bytes are
   kept as `catalog-core.json` / `catalog-ws.json` in WORK with their SHA-256 printed.
2. Planted check: the comparison is repeated on a copy of the first pin with one hex digit changed; it must report that
   pin as differing, otherwise the test fails ("planted pin change not detected").
3. Linux only (else `-- SKIP Linux only: <case>` lines): `midigenesis_mcp --print-config mcp-json` names an absolute
   executable path that exists; `studio bench` host block has `os` != "unknown" and `logical_processors` > 0 and
   `peak_working_set_bytes` > 0; `midigenesis_ws studio keys list` exits non-zero naming `studio.host.no_key_store`.

# Contract: gui.r7_linux_offscreen

`QGuiApplication::platformName() == "offscreen"`; for shell in {classic, studio2}: the window is created with isolated
paths, shown, has a non-empty title, processes events and closes; off Windows the text scale reads 100 and animations on.
