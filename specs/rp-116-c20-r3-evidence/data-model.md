# Data model: Evidence C20-R3

Base schema: `lit/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`; additions in **bold**.

- **Reason C20-R3** (`reasons[2]` in `lit/C20.json`): id, text, revised_text ("same"), status (supported), links[] (3
  counted), contrary[] (empty), note, argument_note (at most 4 sentences), **argument_note_revision** (created, 2).
- **Link** (merged Sturm): all scout fields with **revision: 3**, **merged_from: "scout-repro"**, **music_domain: true**,
  **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Contrary entry** (only if found): worker-brief fields with revision 3, **merged_from: "rp-116-search"**,
  music_domain, verification.
- **Screening row**: 7 columns; reason starts "RP-116:"; claim_reason C20-R3.
- **Search-log line**: notes start "RP-116"; contrary queries marked "contrary search".
- **Verification table** (`verification.md`): candidate, identity, version, sha256, locator pages, directness, decision.

States: candidate → verified → merged (awaiting re-review) → counted; or dropped (logged).
