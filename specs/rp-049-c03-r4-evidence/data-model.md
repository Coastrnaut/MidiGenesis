# Data model: Evidence C03-R4

Schema base: `lit/WORKER-BRIEF.md`; umbrella `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C03-R4** (`reasons[3]`): links[] gains up to 2 merged links; contrary[] entries for Yuan et al.
  (doi:10.52202/085713-5653) and Bouthillier (arxiv:2103.03098) get extended `bearing` text; `argument_note`
  rewritten; `no_direct_search` added if no direct link:
  `{"scope": "seed variance or seed reproducibility in symbolic or LLM music generation", "queries": [...],
  "sources": ["openalex","crossref"], "conclusion": "none found" | "found: <work_key>"}`.
- **Merged link**: all scout fields kept plus `"revision": 3` (integer) and `"merged_from": "scout-music"`.
- **Search-log line**, **Screening row**: as umbrella.
