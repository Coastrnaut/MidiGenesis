# Data model: Evidence C08-R1

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C08-R1** (`reasons[0]` in `lit/C08.json`): id, text, revised_text, status, links[], contrary[], note,
  argument_note (<= 4 sentences).
- **Link** (existing three): unchanged.
- **Link (merged)**: all scout fields kept (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, revision, scout) with `"revision": 3`, `"merged_from": "scout-repro"`; empty identity
  fields may be filled with resolved values.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> counted | rejected; or candidate -> dropped
(logged).
