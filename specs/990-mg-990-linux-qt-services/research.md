# Research: MG-990

## R1 Linux lock primitive
- Decision: `fcntl(F_OFD_SETLK)` on one byte at offset 2^40 (F_WRLCK for the writer, F_RDLCK for the probe); file opened
  with O_RDWR|O_CREAT|O_CLOEXEC (writer) or O_RDONLY|O_CLOEXEC (probe); description read and written with pread/pwrite,
  ftruncate and fsync.
- Rationale: OFD locks belong to the open file description, so two opens in one process conflict (FR-002), and they are
  released on close or process end. Linux 3.15+ (every supported distribution).
- Alternatives: F_SETLK (per process: a second open in the same process would succeed, and closing any descriptor drops
  the lock); flock (whole file, also blocks readers' shared locks semantics differently; NFS caveats).

## R2 Library checks
- Decision: name `*.so` or `*.so.<n>[.<n>...]`; image: `\x7fELF`, EI_CLASS 2 (64-bit), EI_DATA 1 (little-endian),
  e_type 3 (ET_DYN), e_machine 62 (x86-64).
- Rationale: rejects text, Windows DLLs and foreign architectures before dlopen, mirroring the Windows PE check.

## R3 Loading
- Decision: `dlopen(path, RTLD_NOW | RTLD_LOCAL)`; `dlsym`; `dlclose` in the destructor; dlerror text in the message.
- Rationale: RTLD_NOW reports missing dependencies at load time as a typed error instead of a later crash.

## R4 Sandbox and MIDI
- Decision: keep the refusals; see spec Clarifications.
