# Research notes: MG-553 New user workflow

Source: S932 (Kleppmann et al., Local-first software, Onward! 2019); S931 reused. Paraphrased; design inputs only.
The journeys are scripted automation of the UI; their numbers are not a usability result.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S932 Kleppmann et al. 2019 | Keep the primary copy of the data on the person's device; work offline; longevity and user control; servers optional and never the source of truth | A first launch needs no account, key or provider, and the first song lives in a durable workspace on the person's computer before composing | Unsaved in-memory first song; provider sign-in at first launch | `usability.new_user_record` acceptance records |
| S931 (reused) | Binary success per attempt; partial levels reported apart | Each acceptance condition is met, not met or a gap; a gap is never reported as met | Partial credit | checker acceptance rules |

## Limits

- The essay argues for an architecture; it is not evidence about how new users experience this studio.
- The workspace launch path uses the studio's command-line workspace option (the documented migration flag); a person
  starting the studio from its icon gets the default launch, where the journey records the gap.
