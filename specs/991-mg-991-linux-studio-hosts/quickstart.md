# Quickstart: MG-991

Build agent-ninja-release through the token, then
`ctest --preset agent-ninja-release -R "^(cli\.r7_linux_hosts|gui\.r7_linux_offscreen)$" --timeout 900`.
Windows: all pins match; Linux-only cases print `SKIP Linux only`. Linux (L4 CI): the catalog pin and the host checks run.
