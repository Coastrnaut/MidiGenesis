# Research: MG-203 Lead composer

## Decision 1: genre profiles from the existing preset catalog

- **Decision**: genres are MG-060 preset ids (matched by id or display name, case-insensitive). The tempo range, default key, harmonic grammar and role strategies all come from the preset.
- **Rationale**: the presets are already documented in genre terms only (no artists or songs). MG-250 extends the catalog without any change here.
- **Alternatives**: a separate genre table (would duplicate the presets and drift from them).

## Decision 2: form from narrative roles in 4-bar groups

- **Decision**: sections take narrative roles (establish, develop, statement, contrast, rise, climax, release, resolve), loosely following the beginning/middle/end formal-function vocabulary (S017). Lengths are 4-bar groups weighted by type, and long pieces repeat statement cycles. The algorithmic-composition surveys (S043, S044) frame this as a planning layer ("function served") separate from note generation, which other roles do.
- **Limitations**: S017 concerns classical instrumental themes. Only its vocabulary for formal function is borrowed; no claim is made that pop/electronic forms follow Caplin's theory.

## Decision 3: energy shapes as explicit targets

- **Decision**: five shapes (arch, build, wave, steady, late_climax) produce per-section energy targets, with ramps for build sections and the climax placed deliberately. Shaping a tension/energy arc against a narrative is a documented research direction (S062). Our curves are original, simple piecewise functions; no published coefficients are reproduced.
- **Limitations**: energy targets are intent only. Whether listeners perceive the arc is not claimed (no listening data).

## Decision 4: harmony templates that satisfy MG-152 cadence checks

- **Decision**: per narrative role, a 4- or 8-bar roman numeral template (major or minor) ends with the cadence that role calls for: authentic (V-I) for statement, climax and resolve; half (x-V) for establish, develop, contrast and rise; plagal for release. It is emitted with matching cadence goals so the MGL validator confirms them. Modal keys get absolute chord symbols and no cadence goals.
- **Alternatives**: random grammar walks (MG-024). They are not guaranteed to land on the cadence the goal requires, and MG-206 (harmony specialist) owns progression variety.

## Decision 5: provider use is one bounded, minimized, validated call

- **Decision**: one call through the public MG-167 `ModelProvider` with a strict output schema. The user turn holds only the symbolic brief JSON: no free text, paths or secrets, which `promptMinimizationViolation` enforces. Output tokens are capped at min(budget, 1024) and the time budget is checked. The response is validated and any problem falls back to the offline plan. Provenance labels mock providers "mock (protocol test, not a real model)".
- **Rationale**: constitution II and CLAUDE.md (offline default, minimized payload, no silent remote fallback, mocks are not real models).

## Decision 6: artist and song references refused

- **Decision**: free text containing "in the style of", "sounds like", "sound like", "cover of" or "like the song" is refused before any planning.
- **Rationale**: project rule against artist imitation and copied songs. This is a simple marker list, not a classifier; it is documented as such.
