# Contract: accent-shift audition (MG-1495)

```text
struct AccentShiftCopy { Composition song; int shift = 0; int changed = 0; };
struct AccentAudition  { Composition song; int shift = 0; int changed = 0; Buffer audio; };
Result<AccentShiftCopy> accentShiftedCopy(const Composition& song, int shiftSixteenths);
Result<AccentAudition>  accentShiftAudition(const Composition& song, int shiftSixteenths, const RenderOptions& opt = {});
```

- Both refuse `audition.empty` when the song has no note of positive length; `accentShiftAudition` passes on
  `audio::render` errors unchanged.
- The input song is const; the copy differs from it only in note velocities.
- Mute and solo: the render's `respectMute` default (muted parts silent, solo respected).
