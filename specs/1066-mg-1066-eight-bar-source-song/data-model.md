# Data model: MG-1066

- **SourceSection**: label, type, bars (1..512), energy (0..1), roles (TrackRole list), carriesSource (default true),
  transitionIn ("none" | "fill" | "pickup").
- **SongFromSourceRequest**: source Composition (exactly 8 bars, >= 1 chord), sections (1..32), requestedBars
  (= sum of section bars, <= 512), preset id, seed.
- **SongFromSourceReport**: notes (strings), rolesPerSection (label -> role names that sound).
- **ArmSummary**: arm ("repeat_only" | "existing" | "proposed"), sha (SMF sha256), bars, rolesPerSection, findings.
- **ArmComparison**: arms (3, fixed order), uncertainty note; no winner field.
- Findings: MG-1054 `Finding` with codes listed in FR-007.
