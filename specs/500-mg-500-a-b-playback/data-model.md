# Data model: MG-500 A/B playback

Session state only; nothing is stored.

- **AbSide**: `A | B`.
- **AbPair**: `a`, `b` (render copies), `keyA` = `ab|A|<idA>|<mix key>`, `keyB` = `ab|B|<idB>|<mix key>`, `aligned`
  (lines "<track>: <setting> <B value> -> <A value> (A's)" for channel, program, mute, solo, volume, pan),
  `onlyInB` (lines "<track>: only in B, played with its own settings").
- **AbSwitch**: `toSeconds` (same tick, clamped to [0, end of target]), `resume` (= was playing), `text`
  ("Switched to <side> at bar N beat M (playing|paused)").
- **Controller state**: active side, output (in-app | external MIDI), stale flag, switch count, last switch text.
