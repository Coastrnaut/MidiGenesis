# Research: MG-297 Offline release regression

No external research source is required (source register rationale for MG-297 stands: the feature reruns the
project's own suites). The one platform fact the observer relies on is taken from a primary local artefact, the
installed Windows SDK headers (10.0.26100.0), read offline; nothing was fetched.

## R1 Observing a process's network endpoints without administrator rights

- **Decision**: poll `GetExtendedTcpTable` (AF_INET and AF_INET6, `TCP_TABLE_OWNER_PID_ALL` = 5) and
  `GetExtendedUdpTable` (`UDP_TABLE_OWNER_PID` = 1) from `iphlpapi.dll` every 5 ms, filter rows by the owning PID
  of the smoke process and its descendants (Toolhelp32 snapshot).
- **Provenance**: `shared/iprtrmib.h` (enum order of `TCP_TABLE_CLASS` / `UDP_TABLE_CLASS`), `shared/tcpmib.h`
  (`MIB_TCPROW_OWNER_PID`: state, local addr, local port, remote addr, remote port, owning PID;
  `MIB_TCP6ROW_OWNER_PID`: 16-byte addresses with scope ids), `shared/udpmib.h` (`MIB_UDPROW_OWNER_PID`,
  `MIB_UDP6ROW_OWNER_PID`), `um/iphlpapi.h` (signatures). Ports are in network byte order in the low 16 bits.
- **Rationale**: user-mode, no elevation, no driver, works for any executable unchanged.
- **Limitation**: polling can miss a connection opened and closed between two samples. Mitigations: 5 ms period,
  proxy sink (R2), environment scrubbing (R3). Documented in `docs/release/offline-regression.md`.
- **Alternatives rejected**: Windows Firewall per-program rule (needs administrator), ETW kernel network trace
  (needs administrator), packet capture (driver), `netstat -abno` polling (slow, needs elevation for `-b`),
  in-process transport counters (MG-292, not in this tree; can be added as a further signal later).

## R2 Blocking ordinary network use

- **Decision**: a loopback TCP "proxy sink" counts and immediately closes every connection; smoke children get
  `HTTP_PROXY`, `HTTPS_PROXY`, `ALL_PROXY` (and lower-case forms) pointing at it and `NO_PROXY` empty. Any
  proxy-aware attempt is counted (expected 0) and cannot reach a remote host.
- **Limitation**: code that ignores proxy variables is covered only by R1.

## R3 Measuring the default offline configuration

- **Decision**: strip inherited variables whose names contain `API_KEY`, `ANTHROPIC`, `OPENAI`, `LMSTUDIO`,
  `TOKEN`, `SECRET`, `PROXY` (re-set by R2) from smoke children; values are never logged, only names.

## R4 Packaging into a temporary directory

- **Decision**: `cmake --install build/windows-msvc --config Release --prefix <tmp>/stage` is not needed; CPack
  builds the ZIP directly with `cpack --config build/windows-msvc/CPackConfig.cmake -C Release -B <tmp>/cpack`
  (`-B` overrides `CPACK_PACKAGE_DIRECTORY`), then the existing `scripts/check_package.py --zip` verifies contents
  (MG-123) and the smoke runs from the extracted ZIP.
- **MCP**: `midigenesis_mcp` is not installed by the package today; the smoke runs the Release build-tree server
  through the existing scripted client `tests/scripts/mcp_end_to_end.py` and records origin `build-tree`.
- **Studio offscreen**: the package ships only the `windows` platform plugin; the smoke sets
  `QT_QPA_PLATFORM=offscreen` and `QT_QPA_PLATFORM_PLUGIN_PATH` to the build tree's Qt platforms directory when
  the package lacks `qoffscreen.dll`, recording the origin.

## R5 Evidence mapping

- **Decision**: read `.autonomy/ledger.json` (read-only); per ID collect existing `evidence[]` paths, `checks[].log`
  paths (SHA-256 compared to `log_sha256`), and a non-empty `.autonomy/evidence/<ID>/` directory. Batch gates
  recorded under another ID count for every ID that records them.
