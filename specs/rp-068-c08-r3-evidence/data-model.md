# Data model: Evidence C08-R3

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C08-R3** (`reasons[2]` in `lit/C08.json`): id, text, revised_text (unchanged), status, links[],
  contrary[], note, argument_note (<= 4 sentences).
- **Link** (existing three): unchanged. **Contrary** (Foscarin et al.): unchanged.
- **Contrary entry (merged)**: all scout fields kept, plus `"revision": 3`, `"merged_from": "scout-repro"` and a
  `bearing` on R3; empty identity fields may be filled with resolved values.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (C08-R3; a separate row for C08-R4
  belongs to RP-069).

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> kept | rejected; or candidate -> dropped
(logged).
