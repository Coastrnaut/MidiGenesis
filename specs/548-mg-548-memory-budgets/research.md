# Research: MG-548 Memory budgets

- Decision: measure process private bytes (GetProcessMemoryInfo PrivateUsage) and peak working set. Rationale: private
  commit is what a long session exhausts; working set depends on paging. Alternative: heap walks (slow, allocator-specific).
- Decision: byte cap on the legacy undo history by an element-storage estimate. Rationale: the step count (200) alone
  allows 200 full copies of a 1M-note song (gigabytes). Alternative: diff-based history (larger change; the workspace
  already keeps durable history, legacy mode is the migration fallback).
- Decision: reuse the existing byte-bounded LRU render cache and make its cap configurable from settings. Rationale:
  already measured and tested (MG-518).
- Sources (S750 existing, S818): Microsoft PROCESS_MEMORY_COUNTERS_EX (PrivateUsage), Microsoft "Memory Limits for Windows and
  Windows Server Releases" (user address space) - recorded in docs/research/sources.json.
