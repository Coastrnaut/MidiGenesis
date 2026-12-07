# Data model: Evidence C08-R4

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C08-R4** (`reasons[3]` in `lit/C08.json`): id, text, revised_text, status, links[], contrary[], note,
  argument_note (<= 4 sentences).
- **Link** (existing five: 3 counted, 2 partial): unchanged. **Contrary** (Foscarin; Hajič jr.): unchanged.
- **Link (merged, up to 3)**: all scout fields kept, plus `"revision": 3`, `"merged_from": "scout-repro"`; the MEC
  abstract keeps its URL work key and its limitation; empty identity fields may be filled with resolved values.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (C08-R4).

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> counted | partial | rejected; or candidate
-> dropped (logged).
