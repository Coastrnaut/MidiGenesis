# Data model: MG-4112

No new entity or field.

- **Plan key of a side** (used only for the conflict decision): the content hash of its stored plan. Without a stored plan,
  when the song carries a plan as text (`mgl.plan`, a song opened from a project file): the content hash of the plan read
  from that text, or "unread-" and the text's SHA-256 when it cannot be read as a plan. Otherwise "none". Neither the
  attached or detached state nor any lock is part of it.
- **Plan and locks of the merged version**: the target's. A lock that only the incoming side has is not taken over; it is a `left_out` row
  `region_lock:<id>` for bars, `lock:<kind>:<id>` for a track, section, chord or note, with the reason `lock_not_merged` (or
  `both_changed`).
- **Plan conflict**: reported when the incoming key differs from both the base's and the current side's key. Its row keeps
  the values "<state>:<hash>" for display, the reason plan_not_merged, the sentence "Plans are never merged; the target
  keeps its plan." and the single answer keep_current.
- **Merged plan state**: decided by the studio edit's rule on the current side (envelopeWithScore): detached with a reason
  when the merged music differs, otherwise unchanged.
- **Proposal state**: staged -> accepted after a written acceptance (studio.proposal.accepted event), as today.

See research.md R4 for the case table.
