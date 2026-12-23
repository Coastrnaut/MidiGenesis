# Research: MG-3922

- Decision: drive the studio export in process with the MG-1282 fault switch `outputSave`. Rationale: it fails the real save path at
  each step without killing a process; MG-3524 uses the same switch. Alternative: kill a child process (slow, flaky, and the kill
  case is already proven by `core.util_save_atomic_kill`).
- Decision: the new file's reference is the same version exported to an empty folder. Rationale: the studio export adds the
  manifest and its own options; comparing to a direct `writeSmf` would need those copied. Alternative: direct `writeSmf` (rejected:
  couples the test to export options).
- Decision: move part_clip's `writeAll` onto `midi::writeFileAtomic`. Rationale: FR-005; the bytes are the same.
