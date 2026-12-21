# Contract: `studio theory check --details [--style none|power_chords]`

- `--details` adds `details` (`mg.theory.voice_details/1`, see the [data model](../data-model.md)) to the result. Nothing else changes.
- `--details` always runs all version 2 rules; `--rules` selects the existing families only.
- Exit 2 `studio.usage.details`: details with `--notes`, `--style` without `--details`, or an unknown style.
- The existing outcome does not depend on the details.
- Read-only, offline, no change to the song.
