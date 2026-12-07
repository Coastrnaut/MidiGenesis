# Data model: Evidence C19-R3

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions in **bold**.

- **Reason C19-R3** (`reasons[2]` in `lit/C19.json`): id, text, revised_text ("same"), status, links[] (3 counted),
  contrary[] (Longpre et al., Agnew et al.), note, argument_note (4 sentences or fewer), **argument_note_revision**
  (created, 4). No `no_direct_search` (Agnew et al. is a counted direct link).
- **Link** (merged): all scout fields plus **revision: 3**, **merged_from: "scout-eval"**, **music_domain** (Stober and
  Dornis true; Bandy and Vincent false), **verification** {identity_source, identity_ok, sha256_ok, locator_read,
  notes}; directness relabels noted in `verification.notes`.
- **Screening row**: work_key, title, year, stage (full_text), decision, reason (starts "RP-112:"), claim_reason (C19-R3).
- **Search-log line**: date, source, query, filters, returned, examined, notes (starts "RP-112").
- **Verification table** (`specs/rp-112-c19-r3-evidence/verification.md`): one row per candidate.

States: candidate → verified → merged (awaiting re-review) → counted; or candidate → dropped (logged).
