# Quickstart: MG-2045

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0461\.ac01_require_pitch_match_shared_motif$|^mcp\.score_motifs_shared$"
```

Expected: `research_metrics_check: OK (shared_motif)` (rhythm-only pair absent, +5 pair present with transposition 5,
planted skipped step lists the rhythm-only pair) and `score_motifs_shared_mcp_check: OK`.
