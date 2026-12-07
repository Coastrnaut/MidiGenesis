# Data model: Evidence C14-R3

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C14-R3** (`reasons[2]` in `lit/C14.json`): id, text, revised_text, status (`narrowed`), links[], contrary[],
  note, argument_note (<= 4 sentences), no_direct_search (one-line string, added if no direct link is found).
- **Link** (existing four): unchanged; Mouret and Clune, Pugh et al., QDAIF counted (indirect); Jonsson et al. partial.
- **Link (merged)**: Kulesza and Taskar, Neumann et al.; all scout fields kept plus `"revision": 3`,
  `"merged_from": "scout-eval"`, `"music_domain": false`.
- **Contrary entry**: existing (Pugh measure validity; Jonsson Sec 3.5) unchanged; any contrary found by the direct
  search added with a `bearing`.
- **Search-log line**: notes tagged RP-092; the direct-search trail is the full record behind `no_direct_search`.
- **Screening row**: candidates plus examined near-misses with decision and reason.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead; or dropped (logged). Direct search: open ->
closed with a direct link | closed as no-direct.
