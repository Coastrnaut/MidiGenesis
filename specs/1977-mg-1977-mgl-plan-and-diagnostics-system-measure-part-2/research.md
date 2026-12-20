# Research: Plan artist-name scan (MG-1977)

## R1 Where to scan

- Decision: in `checkLlmPlanReply`, on the extracted MGL plan text, before the plan can be adopted.
- Rationale: it is the one gate every model plan passes before the person can approve it and realisation starts; its
  reasons already drive the repair turn.
- Alternatives: an MGL lint rule (rejected: lint runs on the person's own plans too, and the list is caller data not a
  lint setting); a scan at realisation (rejected: too late, the plan is already adopted).

## R2 Phrase list

- Decision: the six phrases of FR-004 ("in the style of", "in the manner of", "sounds like", "like the band", "like the song", "a cover of").
- Rationale: the brief's list (`orch::artistReference`) includes "imitate", "imitation of" and "copy of", which are
  ordinary words in a plan (canonic imitation, a copy of the verse) and would refuse valid plans.
- Alternatives: reuse the brief list (rejected for the false positives above).

## R3 Matching

- Decision: ASCII case folding; an entry's words are matched with any run of spaces or tabs between them; a match must
  not have a letter or digit just before or after it.
- Rationale: the fail mode named in the source is a case-sensitive match missing a lowercase name; whole words avoid
  flagging short names inside ordinary words.
- Alternatives: regular expressions (rejected: CLAUDE.md asks for code readable without regex knowledge).

## R4 What the reason says

- Decision: code `plan.artist_reference`, where `line N`, message quoting the plan's own text at the match (clipped to
  80 bytes), hint "remove artist, band and song names and imitation phrases; write original music".
- Rationale: FR-009; the model sees only what it wrote.
