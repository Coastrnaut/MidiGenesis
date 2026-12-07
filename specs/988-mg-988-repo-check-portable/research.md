# Research: MG-988

- R1 /proc/net format: each line `sl local_address rem_address st tx:rx tr:when retrnsmt uid timeout inode ...`;
  addresses are hex `ADDR:PORT` (IPv4 as one 32-bit little-endian word; IPv6 as four 32-bit words each in host byte
  order); TCP state hex 01..0B (ESTABLISHED..CLOSING; 0A LISTEN). UDP rows have st 07 (unconnected) or 01.
  Owner pid: scan `/proc/<pid>/fd/*` symlinks `socket:[<inode>]`. Decision: implement exactly that; rows whose inode
  has no visible owner get pid 0 (as Windows rows of other users show a pid but are filtered by descendants).
- R2 descendants: read `/proc/<pid>/stat` field 4 (ppid) after the `)` of the comm field; Windows also checks creation
  times to defeat pid reuse; on Linux field 22 (starttime) gives the same guard.
- R3 child start: `pipe` + `fork` + `execve`/`execvp` with stdout/stderr pipes drained by threads; environment given
  as `NAME=value`; working directory by `chdir` in the child; wait with `waitpid(WNOHANG)` polling to honour timeouts;
  kill with `SIGKILL` on the process group (child calls `setpgid(0,0)`).
- R4 proxy sink and self-test child: BSD sockets on 127.0.0.1 (same algorithm as the Winsock code).
- R5 scripts: one include for the host rule keeps every script's Windows branch textually identical (the Windows
  values equal today's literals), so existing script tests are the Windows proof.
- R6 tooling_portable: CMake scripts are guarded for shell commands; host_platform.cmake uses no command at all.
