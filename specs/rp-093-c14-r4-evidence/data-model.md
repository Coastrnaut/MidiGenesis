# Data model: Evidence C14-R4

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C14-R4** (`reasons[3]` in `lit/C14.json`): id, text, revised_text ("same"), status (`supported`), links[],
  contrary[] (empty), note, argument_note (<= 4 sentences), no_direct_search (one-line string, added if none found).
- **Link** (existing three): unchanged, all counted (Le Digabel and Wild, Sterne et al., Gelbart et al.).
- **Link (merged)**: Bussemaker et al., Shadbahr et al., Emmanuel et al. (if not redundant); all scout fields kept plus
  `"revision": 3`, `"merged_from": "scout-eval"`, `"music_domain": false`.
- **Contrary entry**: added only if the contrary query finds a verified full-text work, with a `bearing`.
- **Search-log line**: notes tagged RP-093; holds the full direct and contrary trail.
- **Screening row**: candidates (including a redundancy drop) and examined near-misses.

State: candidate -> verified -> merged (unreviewed) | dropped as redundant or failed (logged); direct search: open ->
closed with a direct link | closed as no-direct.
