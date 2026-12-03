# Research: Argument node C08

- **Decision**: Warrant = R1 (MIDI events are a pervasive interchange format read by common toolkits) + R3 (MusicXML
  carries notated structure MIDI lacks) make outputs inspectable in other tools; R2 (tick and tempo timing make onsets
  and beats computable) makes event-level comparison well defined; R4 (canonical, music-aware comparison makes
  differences countable) makes roundtrip losses measurable rather than assumed. **Alternatives**: argue deterministic
  roundtrip from the formats (rejected: each format omits what the other carries; the tool pair decides).
- **Decision**: Strongest counterargument = `counterarguments.md` C08 (roundtrip is a property of the exporter/importer
  pair; tool artefacts), plus "Encoding Matters" if merged. Response: concession (tool-pair dependence, exporter
  differences invisible in rendering) and rebuttal of scope (the paper names its pair and measures losses in X5).
  **Rationale**: umbrella rule (it undercuts R1, R3 and R4 at once and has music evidence).
- **Decision**: Experiments: X5 (21/44 identical; MGL 19/20; `generate` 2/24; 2,521 lost same-pitch overlaps, none
  added; MIDI re-import and tempo/metre comparison not run) bears on R4 and the claim's roundtrip part as repository
  evidence; X1 (72/72 and 60/60 byte-identical, one machine) bears on "deterministic" for a fixed build only.
  **Alternatives**: X4 (transaction safety; belongs to C07), X6 (metric behaviour; C13).
- **Decision**: Edges: C08 with C07, C09, C20 (pillar P4: state kept intact and reproducible), C08 depends-on C01
  (compiled output is what is exported and roundtripped), C08 supports C05 (tools inspect exported symbolic data,
  proposed), qualified-by C13 (loss counts are diagnostics, not quality). Final list set after reading the C05 and
  C13 rows in `argument-map.md` during Phase B.

## Review round 5 (review-round5-C08.json, 2026-12-03)

- **Decision**: Apply every wording proposal verbatim (TSM "six of seven pairs", SMB gap qualified as quartet, "after the first tick", smf.cpp:231-251 applied at :317, node "doubled pitches, unequal chord durations"). **Rationale**: re-checked against SMB Table 2 (quartet 92.3/93.3 vs 39.8/82.9) and origin/main a3408665 (package.cpp:249-250 bpmAt(0); smf.cpp:231-251, call :317). No count changes.
- **Decision**: manuscript.md Sec 3.8 is not edited in this pass (another agent holds it); the replacement "first bar" -> "first tick" is reported to the lead.
- Node words: 275 by `wc -w` on the whole file including the heading (round-4 method), 273 without the heading; limit 275.
