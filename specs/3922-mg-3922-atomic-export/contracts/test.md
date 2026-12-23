# Contract: atomic export check

| Test | Pass when |
|------|-----------|
| `backlog.cap_0502.ac04_atomic_export` | prints `atomic_export_check: OK`; for mid and musicxml, at Create, Write, Flush and Replace the export fails with `studio.io.output`, the target keeps its old bytes and the folder holds only the old names; at FolderFlush the target is the new file; with no fault the target equals the reference; 0 leftover files; the planted `partial-write` copy is refused; the log names `core.util_save_atomic_kill` and the MG-1041 bundle replace tests |
