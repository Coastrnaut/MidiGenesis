# Data model: Evidence C20-R4

Base schema: `lit/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`; additions in **bold**.

- **Reason C20-R4** (`reasons[3]` in `lit/C20.json`): id, text, revised_text, status (narrowed), links[] (Pineau, Raji,
  Raff counted; Simmhan partial), contrary[] (Pineau Sec 2.4, Raff Sec 3.2), note, argument_note (at most 4
  sentences), **argument_note_revision** (created, 3).
- **Link** (merged): all scout fields with **revision: 3**, **merged_from: "scout-repro"**, **music_domain: true**,
  **verification** {identity_source, identity_ok, sha256_ok, locator_read, eligibility, notes}; `version` states
  "author copy" where applicable.
- **Screening row**: 7 columns; reason starts "RP-117:"; claim_reason C20-R4.
- **Search-log line**: notes start "RP-117".
- **Verification table** (`verification.md`): candidate, identity, copy type, sha256, locator pages, eligibility
  (tested | observed case | reasoned analysis | opinion-only), directness, decision.

States: candidate → verified → merged (awaiting re-review) → counted; or dropped (logged).
