# Data model: Evidence C03-R1

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C03-R1** (`reasons[0]` in `lit/C03.json`): id, text, revised_text, status, links[], contrary[], note,
  argument_note (<= 4 sentences).
- **Link** (existing three): directness changes only (direct -> indirect for the two surveys); all other fields kept.
- **Contrary entry (merged)**: all scout fields kept (work_key, title, authors, year, venue, doi, arxiv, openalex, url,
  version, access, locator, finding, entailment, bearing, context, limitations, directness, counterevidence,
  cache_sha256, cache_file, source_url, target_reason, verdict_proposed, rebuttal_hint, scout) plus
  `"revision": 3`, `"merged_from": "scout-contra"`; empty identity fields may be filled with resolved values.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> counted | rejected; or candidate -> dropped
(logged).
