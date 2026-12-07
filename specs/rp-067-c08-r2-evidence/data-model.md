# Data model: Evidence C08-R2

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C08-R2** (`reasons[1]` in `lit/C08.json`): id, text, revised_text, status, links[], contrary[], note,
  argument_note (<= 4 sentences).
- **Link** (existing three): unchanged. **Contrary** (existing two): unchanged.
- **Link (merged)**: all scout fields kept, plus `"revision": 3`, `"merged_from": "scout-repro"`; `limitations` keeps
  "audio annotation files, not MIDI"; empty identity fields may be filled with resolved values.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> counted | partial | rejected; or candidate
-> dropped (logged).
