# Research notes: MG-426 Drum lanes

Sources: S660, S661 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S660 MIDI association, General MIDI Level 1 page | GM1 is the baseline for interoperable sounds and note mapping; the percussion key map is part of the specification (RP-003, not read) | Naming rows with the GM1 map matches what any GM synthesizer plays on channel 10 | GM2 or vendor kit maps; user maps | `core.pianoroll_drums` |
| S661 Hass, Introduction to Computer Music, ch. 3 (General MIDI) | Lists the 47 percussion sounds on notes 35..81 played on channel 10 | An oracle table written from a second source catches typos in the implementation table | No oracle | `core.pianoroll_drums_oracle`, committed oracle file |

Design notes (project decisions):

- Classification is by channel only (zero-based 9). Role and name only produce a notice when they disagree, so an
  imported "Drums" track on another channel is never mislabelled.
- Drum lanes keep the roll's linear pitch rows, so hit testing, snapping, selection and creation are unchanged; only the
  strip, the accessible texts and note labels change. A compact (used rows only) view is a recorded non-goal.
- Audition already uses the active track's channel through the MG-520 KeyAuditioner behind the MG-421 transport bridge;
  the lane presentation exposes the same channel and the widget test checks that they agree.

## Limits

- The GM1 specification PDF was not read; names rely on a secondary reproduction (S661) whose spelling is adopted.
- No listening or human evaluation; automated checks only.
