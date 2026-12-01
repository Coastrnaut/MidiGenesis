# Data model: MG-534 DPI scaling

No persisted data.

- **ClipFinding**: path (objectName chain), actual size (logical px), needed size (minimum size hint or text advance), reason.
- **Run**: scale (1, 1.25, 1.5, 2), font factor (1, 1.5), window size (1280x800 logical), controls checked, findings.
- **HitProbe**: surface (legacy roll, key strip, timeline marker, timeline lane, timeline clip render), item, logical point, result item, pixel colour at point x device pixel ratio.
