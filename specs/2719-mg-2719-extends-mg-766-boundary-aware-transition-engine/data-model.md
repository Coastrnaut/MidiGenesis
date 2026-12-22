# Data model: MG-2719

- **RegenFormPosition** (new): `section` (name, "" when none), `next` (name of the section starting at the span end,
  "" when none), `cue` (FormCue: sectionIndex, sectionCount, tension; cadences empty), `onBoundary` (bool),
  `reason` ("shaped" | "not on a section boundary" | "no following section" | "no sections").
- **RegenSpec.formAware** (new, bool, default false).
- **RegenReport** (new fields): `formSection`, `formNext` (strings, empty when off), `formBoundary` (the reason;
  empty when off). Section name = label, else type.
