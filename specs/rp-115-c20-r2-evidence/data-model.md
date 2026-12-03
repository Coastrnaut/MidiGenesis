# Data model: Evidence C20-R2

Base schema: `lit/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`; additions in **bold**.

- **Reason C20-R2** (`reasons[1]` in `lit/C20.json`): id, text, revised_text, status (narrowed), links[] (mir_eval and
  Musgrave counted; MusPy and MARBLE partial), contrary[] (mir_eval Sec 5), note, argument_note (at most 4 sentences),
  **argument_note_revision** (created, 3).
- **Link** (merged): all scout fields with **revision: 3**, **merged_from** ("scout-repro" or "rp-115-search"),
  **music_domain** (true for both candidates), **verification** {identity_source, identity_ok, sha256_ok,
  locator_read, notes}; the `entailment` starts with "confound:" or "isolation:".
- **Screening row**: 7 existing columns; reason starts "RP-115:"; claim_reason C20-R2.
- **Search-log line**: notes start "RP-115".
- **Verification table** (`verification.md`): candidate, identity, sha256, locator pages, half supported, directness,
  decision.

States: candidate → verified → merged (awaiting re-review) → counted; or candidate → dropped (logged).
