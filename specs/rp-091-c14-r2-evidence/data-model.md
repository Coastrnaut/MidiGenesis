# Data model: Evidence C14-R2

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C14-R2** (`reasons[1]` in `lit/C14.json`): id, text, revised_text, status (`narrowed`), links[], contrary[],
  note, argument_note (<= 4 sentences).
- **Link** (existing three): unchanged, all counted (Akhter direct by review/matrix label, Freitas and Guimaraes,
  Kapoor).
- **Link (merged)**: Chen and Li, Emmerich and Deutz; all scout fields kept (including scout_note) plus
  `"revision": 3`, `"merged_from": "scout-eval"`, `"music_domain": false`.
- **Contrary entry (merged)**: Xin et al., Golovin and Zhang; all scout fields kept (finding, entailment, bearing,
  rebuttal_hint, target_reason, verdict_proposed ...) plus `"revision": 3`, `"merged_from": "scout-contra"`,
  `"music_domain": false`; empty `openalex` filled with the resolved ID.
- **Search-log line** (notes tagged RP-091) and **screening row** as in the worker brief.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> kept | rejected; or dropped (logged).
