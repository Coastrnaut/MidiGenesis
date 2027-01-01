# Offline release regression (MG-297)

One command reruns the whole native regression, builds the package, proves the shipped programs stay offline
and maps every round-2 feature (MG-137..MG-301) to its evidence.

```powershell
cmake -P cmake/release_regression.cmake                                # mid-round
cmake -DREQUIRE_COMPLETE_MAPPING=ON -P cmake/release_regression.cmake  # final run
```

Options: `-DOUT_DIR=<dir>` (default `.autonomy/evidence/MG-297/<run-id>`), `-DKEEP_PACKAGE=ON`, `-DJOBS=<n>` (16).
MG-857 (R6-282) moved the runner from `scripts/release_regression.ps1` to CMake (same steps, same manifest keys) and
the probe from `scripts/offline_probe.py` to `mg_repo_check offline-probe`.

## Steps and outputs

| Step | Command | Output |
|------|---------|--------|
| configure | `cmake --preset windows-msvc` | `configure.log` |
| build-debug | `cmake --build --preset windows-msvc-debug` | `build-debug.log` (Debug is built; its tests are skipped by owner decision) |
| build-release | `cmake --build --preset windows-msvc-release` | `build-release.log` |
| test-release | `ctest --preset windows-msvc-release` | `test-release.log` |
| core-configure / core-build / core-test | Qt-free presets | three logs |
| package | `cpack ... -C Release -B build/release-regression/<run-id>/cpack` | `package.log` |
| package-check | `cmake -DMG_PKG_ZIP=... -DMG_PKG_LAUNCH=ON -P cmake/check_package.cmake` (MG-123) | `package-check.log`, `package-manifest.json` |
| offline-smoke | `cmake/release_regression.cmake` extracts the ZIP, then `mg_repo_check offline-probe smoke --origin package ...` | `offline-smoke.log`, `offline-smoke.json` |

`manifest.json` records each step's command, status (`passed`, `failed`, `skipped`), exit code, log SHA-256,
duration and finish time, plus source revision, dirty flag and tool versions. The verdict is `clean` only when
every step passed; after a failure the remaining steps are `skipped`, never passed, and the script exits 1. The
package, package-check and offline-smoke steps run with TEMP and TMP set to the temporary directory.

## Offline proof

`mg_repo_check offline-probe` runs each smoke command and samples the Windows IP Helper connection tables (TCP IPv4/IPv6
and UDP IPv4/IPv6, rows with the owning process id) every 5 ms, keeping rows owned by the command or any of its
descendants. Violations: a non-loopback remote endpoint, a listener on a non-loopback address, or a UDP socket
bound to a non-loopback address. A process that names a watched one as its parent but started before the command is
foreign, because Windows uses process ids again. Where a start time cannot be read, or the parent has already ended, nobody can
tell: the process and everything below it are in doubt. `pids_skipped` in the report and `skipped=` in the command's line count
them. Their endpoints are listed apart (`skipped_endpoints`). They fail the command only when one
would be a violation, with the line "could not tell whether process N belongs to the program". On Windows the
start time of each process taken in is kept and read again before one of its endpoints is recorded for the first time. If the
number has passed to another process by then, that process is judged anew. If the time can't be read, the endpoint counts as in
doubt. No administrator rights, firewall rules, drivers or packet capture are used.

Smoke commands (package origin unless noted): `midigenesis --version`, `catalog`, `generate` → `validate` →
`export` in a temporary directory; a full MCP stdio session through `tests/scripts/mcp_end_to_end.cpp`
(build-tree server: the package does not ship `midigenesis_mcp` today); `midigenesis_studio --smoke-test` with the
offscreen platform (the package ships only the `windows` platform plugin, so the developer Qt offscreen plugin is
supplied and recorded as `platform_plugin_origin`). Package commands run with a PATH of only the package `bin`
directory and the system directories, as in `check_package.py --launch`.

Blocking: `HTTP_PROXY`, `HTTPS_PROXY`, `ALL_PROXY` (both cases) point at a loopback sink that counts and refuses
every connection, `NO_PROXY` is empty, and inherited variables whose names contain `API_KEY`, `ANTHROPIC`,
`OPENAI`, `LMSTUDIO`, `TOKEN`, `SECRET`, `PROXY` or `CLAUDE` are removed (the report records only how many; values are never logged).
The verdict `offline` needs every command to exit as expected with samples > 0, zero violations and zero proxy
attempts.

**Limit**: polling can miss a connection opened and closed entirely between two samples outside the proxy path. The process
tree is walked every 10 samples (about 50 ms), and at once when a sample shows a process that no earlier sample showed. A
process that ends, or whose parent ends, before that walk cannot be traced to the command, and its connection is missed.
That includes a process whose parent started and ended between two walks. Putting each process with an ended parent into doubt would close this gap, but other programs leave such processes behind
too (a compiler cache server, an updater), and their listeners and connections would fail the command. On Windows a job object,
which lists exactly the command's processes, would close it properly.
If the list of processes can't be read, the probe tries again at once, 10 times within about 50 ms. If it still fails, the
report carries `observer_error` and the command fails.
The 5 ms period and the proxy sink reduce this blind spot; they do not remove it. Commands that finish in a few
milliseconds (`--version`, `catalog`, `validate`) are often observed in a single sample; each command's sample
count is recorded in `offline-smoke.json` (`samples`) so the strength of the observation is visible, and longer
commands (MCP session, studio, export) are sampled tens to hundreds of times. In-process transport counters
(MG-292) can be added as a further signal once merged.

## Before acceptance (MG-585)

Since the owner amendment of 2026-12-01 the studio offers AI generation first, so the release proof is "no outbound
connection before the person accepts" rather than "offline forever". `mg_repo_check offline-probe pre-acceptance
--studio <midigenesis_studio.exe> --qt-bin <Qt bin> --out offline-pre-acceptance.json` launches the studio with
`--smoke-offer-pending` (the AI offer pending, nothing accepted; the stored per-user choice is read, never written)
under the same observer, proxy sink and scrubbed environment. It passes only with exit 0, the policy line
`online-offer: ... contact=refused ...` on stdout, zero non-loopback endpoints and zero proxy attempts (schema
`midigenesis.offline-pre-acceptance`). The same polling limit applies. CTest: `release.offline_pre_acceptance`.

## Evidence map

For each ID: ledger `evidence[]` and `checks[].log` paths that exist (recorded `log_sha256` must match), and a
non-empty `.autonomy/evidence/<ID>/` directory; the spec directory is listed but is not evidence on its own.
Default mode fails only on broken evidence of passed features or IDs missing from the ledger; release mode also
fails on any unmapped or not-passed ID. The tool only reads the ledger.

## Default CTest coverage (fast)

`governance.offline_probe_selftest`, `governance.offline_probe_negative`, `governance.evidence_map_negative`,
`governance.evidence_map`, and in Qt builds `release.offline_smoke` (the same smoke on the build-tree programs) and
`release.offline_pre_acceptance` (MG-585, the studio with the AI offer pending).
The full regression is never part of the default suite.
