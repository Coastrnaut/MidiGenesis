# Research: MG-351 Power-loss testing

Sources (S708, S709; read-only page fetches on 2026-12-01; paraphrased):

- **S708 Microsoft "TerminateProcess function" (Remarks)**: unconditionally ends a process; DLL global state may be
  left inconsistent; pending I/O is cancelled or completed before the process object exits; a process terminating
  itself does not return from the call.
- **S709 Microsoft "FlushFileBuffers function" (Remarks)**: writes buffered file data to the device; disk caching can
  make frequent flushes inefficient; critical data needs unbuffered/write-through I/O.

Existing: S360/S361 (WAL, synchronous FULL), S368 (how to corrupt: drives that acknowledge unsynced writes), S369.

## Decisions

- **Decision**: terminate the helper from inside the statement hook at exact boundaries. **Rationale**: S708 - immediate,
  no clean-up code runs, like a crash; exact boundaries give full coverage of one transaction rather than random timing.
  **Alternative**: random-time external kills (kept only for between-save kills).
- **Decision**: report hardware power cut as not performed. **Rationale**: S708 termination leaves the OS cache intact;
  S709/S368 show durability against power loss depends on flushes reaching the device and on drive behavior, which
  process tests cannot observe.
- **Optional owner procedure (not performed)**: on a spare machine with write caching as shipped, run the helper with a
  large `<saves>` count on a local SSD, cut mains power while it prints ACK lines, record the last ACK seen on a second
  machine (e.g. over a serial or network console), power on, run the reopen checks; repeat at least 10 times; report
  drive model and cache setting.
