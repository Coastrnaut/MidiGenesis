# Data model: Evidence C03-R2

Schema base: `lit/WORKER-BRIEF.md`; umbrella `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C03-R2** (`reasons[1]`): existing fields unchanged except `argument_note`; optional new link(s) with
  `"revision": 3`; optional `no_direct_search` (added only for the structural-parameter gap):
  `{"scope": "structural parameter adherence (form, length, repetition, phrase) in training-free generators",
  "queries": [{"date","source","query","returned","examined"}], "sources": ["openalex","crossref"],
  "conclusion": "none found" | "found: <work_key>"}`.
- **Link** (new, if any): full umbrella link schema plus `source_url`, `cache_file`, `revision`.
- **Search-log line**, **Screening row**: as umbrella.

Note: C03-R2 already has 1 direct link (MorpheuS, tension), so `no_direct_search` here documents a scoped gap, not the
reason-level no-direct closure.
