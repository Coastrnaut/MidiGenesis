# Data model: Evidence C07-R2

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C07-R2** (`reasons[1]` in `lit/C07.json`): id, text, revised_text, status (`narrowed`), links[], contrary[],
  note (+ C09 clause), argument_note (<= 4 sentences), `no_direct_search` (new, only if no direct crash study).
- **no_direct_search**: {scope: "crash-time sub-question; R2 keeps its direct link (SeraEdit)", question: "direct music/DAW/score-editor study of crash-time or mid-commit partial changes",
  sources: [OpenAlex, Crossref, WebSearch], queries: N (>= 6, see search-log lines dated in Phase B with tag C07-R2),
  date, outcome}.
- **Link (new, optional)**: full link schema, `"revision": 3`, unreviewed.
- **Search-log line**: {date, source, query, filters, returned, examined, notes}; notes start with "C07-R2".
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (= C07-R2).

State: query -> hits screened -> (included: verified -> link, unreviewed) | (excluded: logged); closure ->
no_direct_search.
