# Data Model: MG-990

- **Lock file** `<dir>/workspace.lock`: bytes 0..4095 hold the `mg.workspace.lock/1` JSON description (schema, pid, app,
  appVersion, startedAt, session, state held|released); the lock byte is at offset 2^40 (beyond end of file).
- **LockAttempt / LockProbe / LockDiagnosis**: unchanged (include/midigenesis/workspace_qt/project_lock.h).
- **LibraryFormat**: WindowsX64 (PE, machine 0x8664, `.dll`) | LinuxX64 (ELF64 LE, ET_DYN, EM_X86_64, `.so[.n...]`).
