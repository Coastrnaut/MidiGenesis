# Research: MG-3321

- Decision: catalogued names are the theory instrument catalogue (`theory::instruments()`), written with spaces ("french horn" for french_horn, "electric piano", "synth lead"); names already part words (strings, flute, trumpet, piano, guitar) are left to the existing reader. Rationale: prompts using them plan exactly as before.
- Decision: own part of a catalogued name is its catalogue role; choir (role Other) binds to Pad. Uncatalogued names: own part by family (sitar, banjo, harp, mandolin, ukulele: guitar; organ, accordion: piano; saxophone, sax, oboe, bassoon, harmonica, bagpipes: winds; marimba, xylophone: lead; tuba, trombone: brass).
- Decision: the report reads the composed song's track of the part (first track with that role) and its GM program; realised when it equals the catalogue program. Rationale: AC-1 asks the notes' track, not the plan label.
- Decision: names are listed in promptReading so the MG-2207 notice stops naming them (blanking rule).
- Finding: gmProgramName(int) (export/production_midi.h) is in mg_core and gives "Choir Aahs" for program 52.
- Finding: the CLI generate path plans through planFromConstraints, so the planner change reaches the song.
- Finding: no golden prompt holds a name of FR-001.

## Implementation finding (2026-12-22)

- Decision: the composer's preset roles path kept the preset's instrument for a role the preset already has, so a planned instrument name was not played. A plan flag `instruments_applied` (written only when true) makes requestFromPlan pass the names as a per-role instrument override; stored plans, which never carry the flag, keep their programs.
- Alternatives: always pass plan instrument names (rejected: AI plans already store names that were never played, so their replay would change).
