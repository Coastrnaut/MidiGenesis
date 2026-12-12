# Shared files after MG-1030 (for the lead and successors)

MG-1030 goes first on S13, S14 and S20 (round8 shared-file order). Final paths at the MG-1030 head:

| Seam | File | Path after MG-1030 | Change by MG-1030 |
|---|---|---|---|
| S13 | edit.cpp | `src/generators/edit.cpp` | none (single regeneration file, stays at the subsystem root; clarification Q5) |
| S14 | variant_jobs.cpp | `src/orchestration/variants/variant_jobs.cpp` | pure move (git mv) only, no content change |
| S20 | main.cpp (option table) | `src/cli/main.cpp` | none (legacy CLI stays; `src/cli/studio_*` stays too, pinned by docs/lab/reference/cli/parity-map.json) |

Successors (MG-1059 for edit.cpp behaviour, the S14 and S20 owners) branch from or merge this head and use these
paths. Other paths that changed are listed in evidence/move-map.tsv (70 files).
