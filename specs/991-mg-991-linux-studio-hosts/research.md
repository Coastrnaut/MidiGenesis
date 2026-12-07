# Research: MG-991

## R1 Which outputs to pin
- Decision: only outputs that depend on the binary and committed inputs and change only with a format revision: the MGL
  grammar (JSON and EBNF) and `mgl validate` of a committed dev fixture. Hash = SHA-256 of the raw standard-output bytes.
- Rationale: clock, host, path and version strings would make the pins move for reasons unrelated to the Linux work.
- Alternatives: golden files (larger, duplicate the existing goldens); hashing stderr (diagnostic wording may legitimately change).

## R2 Cross-platform catalog
- Decision (revised 2026-12-07): no catalog hash pin; both catalogs are checked for platform-dependent bytes on every
  platform and their bytes kept for the Linux CI comparison. The first design pinned the core catalog as `all`; the next
  main merge (new stats commands) moved it, and determinism pins may never change in place.
- Rationale: the catalog is generated data with LF line endings; the other commands go through console text mode on
  Windows, so their Linux bytes are compared on the Linux CI only once a Linux record exists (L4).

## R3 Executable path and binary hash on Linux
- Decision: `std::filesystem::read_symlink("/proc/self/exe")`; the hash reads `/proc/self/exe` directly.
- Rationale: argv[0] may be relative or a PATH lookup; /proc/self/exe is the kernel's own record of the image.

## R4 Host facts on Linux
- Decision: /proc/cpuinfo "model name" (first), sysconf for processors and memory, uname for the system, getrusage for
  the peak resident set (ru_maxrss is in kilobytes on Linux).
- Alternatives: /proc/meminfo (parsing), sysinfo(2) (equivalent; sysconf is POSIX).

## R5 Offscreen window test
- Decision: create `MainWindow` with isolated settings/journal/library paths in a temporary directory, an in-memory
  credential store, mock MIDI port factories and no audio device, for the classic and the `studio2` shell; show, process
  events, close. Pattern from tests/gui/test_accessible_alerts.cpp.
