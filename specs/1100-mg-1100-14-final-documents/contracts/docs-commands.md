# Contract: cmake/docs_commands.cmake (manual / docs CI only)

```
cmake -DCANDIDATE_BIN=<Release bin dir> -DREPO_CHECK=<mg_repo_check> -DROOT=<checkout> -DOUT=<build-tree dir>
      [-DFILES=README.md;docs/user-guide.md;...] -P cmake/docs_commands.cmake
cmake -DSELF_TEST=ON -P cmake/docs_commands.cmake     (planted stale command, invented MCP tool, unbacked label,
                                                      publication claim, digest mismatch; each must fail)
```
- Runs each `sh`/`powershell` block under `offline-probe watch --deny-loopback` on a clean temporary profile;
  validates `mgl` blocks; checks MCP tool names against the registry; recomputes composer digests.
- Quality labels: a line containing "verified", "qualified" or "tested with" must cite a MG-1097 area id.
- Prints `docs commands: ok=<n> failed=<n> sha=<sha>`; exit 1 on any failure. Writes only under OUT.
- Never included by any CMakeLists.txt, test preset or gate step.
