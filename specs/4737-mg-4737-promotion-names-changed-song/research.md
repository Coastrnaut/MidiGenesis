# Research (MG-4737)

## R1: where the finding is made

- Decision: in `stagePromotion`, and in `promoteDraft`, which merges without it.
- Rationale: MCP, `midigenesis_ws`, `studio branch promote`, `studio proposals accept`, Promote candidate, Accept part and the A/B panel all
  go through `stagePromotion`.
- Alternative considered: each route works it out. That is how the finding got lost.

## R2: newer notes that would go

- Decision: walk back from the common version along first parents. At each older version, the notes that the song gained since it are compared
  by value (part, pitch, start, length, loudness) with the draft. The draft counts as made from the older version when it has none of the
  gained notes, has back every note the song lost since, and shares at least one note with it. All of the last 50 versions are looked at; a
  version that does not fit is passed over, and only an unreadable one ends the walk. The oldest version that fits, and since which notes
  would go, is named, with the gained notes that are in the song and not in the result.
- Why it is not ended at the first misfit: version 3 has bass note B1, version 4 adds a lead and changes the bass to B2, version 5 puts B1
  back. A draft from version 3 on version 5 has B1, which the song "gained" since version 4, so version 4 does not fit. Version 3 does.
- Cost: a result that has every note of the song ends the check before any version is read. The list of proposals, which only shows their
  state, leaves the check out.
- Rationale: an old score sent with a fresh token (R274) looks exactly like this. A draft that rewrites one part keeps the other parts'
  changes and is not named. Notes are compared by value because the old score's own new note can have the number of a newer note.
- Alternatives considered: naming every note a promotion removes (every rewritten part would warn); comparing numbers only (misses the
  shared number); refusing (the program cannot know the intention).
- Limit: an old score whose sender also happened to include even one of the newer notes is not found, and none of the notes it takes out are named. MG-4772 lets the sender say the version.

- A draft that writes the whole song anew shares nothing with an older version and is not named. A draft that rewrites exactly the part that
  the last version added is named: the notes do go.

## R3: changes of the plan

- Decision: the comparison value of the merge (MG-4112) decides whether the plan changed; the plans' canonical JSON, part by part, names what.
- Rationale: attached and detached already do not count there, and the plan text of an imported song is read there.
- Alternative considered: a text diff of the plan (`studio plan diff`): lines, not names.

## R4: parts over another key or metre

- Decision: `staleParts` of the draft's side only. The chord finding of MG-1240 already names chords; a part named there is not named again
  for chords alone. Tracks on the percussion channel follow no chord and no key, whatever role they are marked with. This rule counts only
  for the notice of a promotion; merge reports keep going by the role alone (FR-008).
- When the song did not change since the common version, nothing is looked at.

## R5: Run controls

- Decision: the question gets the sentences before the person answers. The host stores waiting edits, then works the sentences out with
  `draftChanges`, the same merge read, which also returns the versions of the draft and the song. The promotion gets these two versions and
  refuses with `ws.service.stale` when either has moved (FR-010).
- Changed 2026-12-31 for MG-5308, which reached main first: a song that moved is not refused but asked about, with its changes named. The
  host then hands over the version just asked about. A draft that moved is still refused.
- Alternative considered: opening the question again by itself. A second question that looks like the first is easily answered unread; a
  message that says what moved is not.
- Alternative considered: only the message after the promotion. FR-009 asks for the notes before.
