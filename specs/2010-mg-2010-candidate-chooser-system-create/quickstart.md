# Quickstart: MG-2010
```
ctest --preset agent-ninja-release -R "^backlog\.cap_0435\.ac01_re_preview_safe_work_after_equivalen$|^core\.approval_inbox$" -j 8 --timeout 900
```
Expected: undo path and restore path each give one Offered re-preview with identical notes; a non-equivalent head gives none; a repeat run stores nothing; `core.approval_inbox` unchanged.
