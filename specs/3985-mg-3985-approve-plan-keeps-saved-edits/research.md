# Research: MG-3985

**D1 Where the id is stored.** Decision: in the payload of the plan's first `plan.revision` event, as `aiPlan`. Rationale: the
id belongs to the plan, not to its content; the draft's JSON and hash stay as they are. Alternatives: a field in the draft
(changes hashes and every comparison of drafts), an own event (two records that can come apart).

**D2 What counts as a change.** Decision: the form's draft compared with the form's draft right after filling. Rationale: the
form drops or normalises some values, so a comparison with the AI's raw plan could show a change that nobody made.
Alternative: a "touched" flag; it stays set after the person undoes a change.

**D3 Stop instead of the AI's plan.** Ruling 361. The way back is an action that exists: File > Compose with AI, or Edit plan.

**D4 Older saved plan.** When the newest saved plan of this AI plan can't be used, an older one isn't taken. Taking it
would silently drop the newer edits.

**D5 Order of saved plans.** By the time of the newest revision; at equal times the later one in the history.

**D6 Command line.** `studio song` approves a plan that the person names; it has no editor and isn't changed.
