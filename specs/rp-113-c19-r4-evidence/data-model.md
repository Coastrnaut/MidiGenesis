# Data model: Evidence C19-R4

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions in **bold**.

- **Reason C19-R4** (`reasons[3]` in `lit/C19.json`): id, text, revised_text ("same"), status, links[] (3 counted),
  contrary[] (none at baseline), note, argument_note (4 sentences or fewer, no "no counterevidence" claim),
  **argument_note_revision** (created, 4). No `no_direct_search`.
- **Link** (merged): all scout fields plus **revision: 3**, **merged_from: "scout-eval"**, **music_domain: true**,
  **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}; `counterevidence` states the
  non-monotonic relation.
- **Contrary entry** (only if a monotonic positive finding is read): link fields plus `bearing`.
- **Screening row**: work_key, title, year, stage (full_text), decision, reason (starts "RP-113:"), claim_reason (C19-R4).
- **Search-log line**: date, source, query, filters, returned, examined, notes (starts "RP-113").
- **Verification table** (`specs/rp-113-c19-r4-evidence/verification.md`): one row per candidate, including the
  statistic checked.

States: candidate → verified → merged (awaiting re-review) → counted; or candidate → dropped (logged).
