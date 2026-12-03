# Data model: Evidence C03-R3

Schema base: `lit/WORKER-BRIEF.md`; umbrella `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C03-R3** (`reasons[2]`): links[] gains up to 3 merged links; existing links change only `directness`;
  `dropped_links` (existing field) kept; `argument_note` rewritten.
- **Merged link**: all scout fields kept (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, scout) with `"revision": 3` (integer) and `"merged_from": "scout-music"`.
- **Screening row** per candidate: stage full_text, decision include | exclude, reason.

State: candidate -> verified -> merged (unreviewed) -> lead re-review -> counted | rejected.
