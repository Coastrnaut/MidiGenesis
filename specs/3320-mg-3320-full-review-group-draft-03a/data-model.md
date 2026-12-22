# Data model: MG-3320

- **BarHarmony**: bar (int, from 1), startTick, heard (optional ChordEvent: symbol, root, pitchClasses), sounding
  (pitch classes heard at all), declared (optional ChordEvent), agreement ("agree" | "differ" | "unknown").
- **NonChordTone**: track (name), trackIndex, bar (from 1), beat (from 1), offset (ticks), pitch, start (tick).
- **HarmonyMap**: bars (vector<BarHarmony>), nonChordTones (vector<NonChordTone>, ordered by start, then track index, then
  pitch), counts {bars, heard, agree, differ, unknown, non_chord_tones}.
