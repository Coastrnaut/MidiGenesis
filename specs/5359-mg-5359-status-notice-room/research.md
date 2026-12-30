# Research

Measured on e94d13961f, offscreen, 1280 px wide, notice "Saved version 12." (letters 12 px wide at 100 %):

| Size | Notice needs | Free today | Fields today |
|---|---|---|---|
| 100 % | 204 | 418 | all full |
| 150 % | 306 | 22 | all full |
| 200 % | 408 | 58 | one short |
| 225 % | 459 | 427 | all short that can be |

- **Decision: count the notice in the fit.** Rationale: the short words exist and are approved; at 150 and 200 % there are fields left to shorten.
  Alternatives: a second line in the bar (Qt's bar has one line; it would move the whole window); a smaller font for the notice (against MG-535).
- **Decision: step aside at 225 %.** Rationale: the short words are used up there, and a song with a folder has more fields.
  Alternatives: cut the save status (against MG-535 FR-005); shorter words for each field (new words, and still not enough with all fields).
- **Decision: width 0 instead of hiding.** Rationale: a hidden label leaves the Tab order and the screen reader, and the owner of the free-space
  label shows and hides it itself. A width of 0 leaves both alone. Alternatives: hide(), rejected for these two reasons.
- **Decision: ten seconds.** Rationale: many notices have no end of their own. Alternatives: as long as the notice (the backup status could be gone
  for hours); shorter (too short to find and read the sentence at large text).
- **Decision: at most half of the bar.** Rationale: a long notice can't be shown whole anyway; its tooltip has it.
