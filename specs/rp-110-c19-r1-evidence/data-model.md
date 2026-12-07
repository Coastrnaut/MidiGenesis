# Data model: Evidence C19-R1

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions for
this round are in **bold**.

- **Reason C19-R1** (`reasons[0]` in `lit/C19.json`): id, text, revised_text ("same"), status (supported), links[],
  contrary[] (Foscarin et al., unchanged), note, argument_note (4 sentences or fewer), **argument_note_revision**
  (created, 4), **no_direct_search** (one-line string, only if no counted or merged link is measured on music).
- **Link** (merged): all scout fields (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version, access,
  locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, revision, scout, claim_reason, scout_note), with **revision: 3**,
  **merged_from: "scout-eval"**, **music_domain** (Souza false; Morreale true) and **verification**
  {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Screening row**: work_key, title, year, stage (full_text), decision (include|exclude), reason (starts "RP-110:"
  with the verification result), claim_reason (C19-R1).
- **Search-log line**: date, source, query, filters, returned, examined, notes (starts "RP-110").
- **Verification table** (`specs/rp-110-c19-r1-evidence/verification.md`): one row per candidate: work key, identity
  source and result, sha256 result, locator read (pages), eligibility, directness decision, decision.

Uniqueness: one entry per study per list per reason; alternative IDs (arXiv of a published work, workshop version)
noted in the entry.

States: candidate → verified → merged (awaiting re-review) → counted (after the lead's re-review); or candidate →
dropped (logged).
