# Data model: Evidence C20-R1

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions for this
round are in **bold**.

- **Reason C20-R1** (`reasons[0]` in `lit/C20.json`): id, text, revised_text, status (narrowed), links[] (3 counted
  plus Gundersen and Boettiger partial), contrary[] (Bouthillier, Atil), note, argument_note (at most 4 sentences),
  **argument_note_revision** (created, 2).
- **Link / contrary entry** (merged): all scout fields (work_key, title, authors, year, venue, doi, arxiv, openalex,
  url, version, access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256,
  cache_file, source_url, verdict_proposed, and for scout-contra target_reason, rebuttal_hint, scout), with
  **revision: 3**, **merged_from** ("scout-repro" or "scout-contra"), **music_domain** (mirdata, Six true; Guix,
  Reproducible Builds, Chen false) and **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Screening row**: work_key, title, year, stage (full_text), decision (include|exclude), reason (starts "RP-114:"),
  claim_reason (C20-R1).
- **Search-log line**: date, source, query, filters, returned, examined, notes (starts "RP-114").
- **Verification table** (`verification.md`): candidate, identity result, sha256 result, locator pages read,
  placement (links | contrary | excluded | skipped), directness, decision.

Uniqueness: one entry per study per list per reason; arXiv twins noted in `version`.

States: candidate → verified → merged (awaiting re-review) → counted (lead re-review); or candidate → excluded/skipped
(logged).
