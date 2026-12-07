# Data model: Evidence C14-R1

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C14-R1** (`reasons[0]` in `lit/C14.json`): id, text, revised_text, status (`narrowed`), links[], contrary[],
  note, argument_note (<= 4 sentences), optional no_direct_search (one-line string).
- **Link** (existing three): unchanged; counted per `claim-evidence-matrix.csv` (Freitas and Guimaraes, Jaques et al.
  counted; Cideron partial, not counted).
- **Link (merged)**: all scout fields kept (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, scout, claim_reason, revision) with `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain"` (true for MetaCompose and Wu et al., false for Caccia et al.).
- **Contrary entry**: existing entries unchanged (Akhter, Kapoor, Cideron, paper X7 marked "repository experiment, not
  literature").
- **Search-log line**: {date, source, query, filters, returned, examined, notes} with notes tagged RP-090.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason.

State: candidate -> verified -> merged (unreviewed) -> reviewed by lead -> counted | partial | rejected; or candidate ->
dropped (logged). Counted total changes only at the lead's re-review.
