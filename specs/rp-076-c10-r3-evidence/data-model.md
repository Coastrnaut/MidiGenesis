# Data model: Evidence C10-R3

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions for
this round are in **bold**.

- **Reason C10-R3** (`reasons[2]` in `lit/C10.json`): id, text, revised_text (unchanged), status (narrowed), links[],
  contrary[], note, argument_note (4 sentences or fewer), **argument_note_revision** (3 → 4). No `no_direct_search`
  (a counted direct link exists).
- **Link** (merged): all scout fields (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, scout), plus **revision: 3**, **merged_from: "scout-sys"**, **music_domain: false**
  (unless the text shows music), and **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Contrary entry** (merged): the link fields plus `bearing`; **merged_from** "scout-sys" (EchoLeak, arXiv
  2611.10395).
- **Mechanism class** (in each merged entry's `context`): destination allowlist | tool/capability allowlist |
  data-flow/isolation policy.
- **Identity correction** (AgentDojo): `verification.notes` records the scout author list replaced and the resolved
  source.
- **Screening row**: work_key, title, year, stage (full_text), decision (include|exclude), reason (with verification
  result and "RP-076"), claim_reason (C10-R3).
- **Search-log line**: date, source, query, filters, returned, examined, notes (tagged RP-076).

Uniqueness: one entry per study per list per reason; alternative IDs (arXiv of a published work) noted in the entry.

States: candidate → verified → merged (awaiting re-review) → counted (after the lead's re-review); or candidate →
dropped (logged).
