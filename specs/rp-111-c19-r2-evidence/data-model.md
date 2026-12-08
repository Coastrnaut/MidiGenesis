# Data model: Evidence C19-R2

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions in **bold**.

- **Reason C19-R2** (`reasons[1]` in `lit/C19.json`): id, text, revised_text ("same"), status, links[] (3 counted),
  contrary[] (Velardo et al.), note, argument_note (4 sentences or fewer), **argument_note_revision** (created, 4).
  No `no_direct_search` (counted direct links exist).
- **Link** (merged, Deng et al.): all scout fields plus **revision: 3**, **merged_from: "scout-eval"**,
  **music_domain: true**, **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}; scout
  `claim_reason` text ("not assigned; found while searching C19-R3") kept, with the lead's assignment noted.
- **Contrary entry** (merged, Flexer; Daikoku et al.): scout fields including `bearing` and `rebuttal_hint`, plus
  revision 3, **merged_from: "scout-contra"**, music_domain true, verification block, directness relabelled direct with
  a logged note.
- **Screening row**: work_key, title, year, stage (full_text), decision, reason (starts "RP-111:"), claim_reason (C19-R2).
- **Search-log line**: date, source, query, filters, returned, examined, notes (starts "RP-111").
- **Verification table** (`specs/rp-111-c19-r2-evidence/verification.md`): one row per candidate.

States: candidate → verified → merged (awaiting re-review) → counted; or candidate → dropped (logged).
