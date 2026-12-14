# Contract: write classes (mg_mcp)

| Declared side effect | Name | produces | keeps |
|---|---|---|---|
| ReadOnly | `*.preview`, `*.compare`, `evaluate.*` | DryRun | Nothing |
| ReadOnly | generate-class (preview ideas) | MusicalMaterial | Nothing |
| ReadOnly | other | Evidence | Nothing |
| CandidateWrite | generate-class | StoredCandidate | CandidateOnly |
| CandidateWrite | other | MusicalMaterial | CandidateOnly |
| ProjectMutation | any | HostAction | SongWithApproval |
| Export | any | OutputFile | File |

`checkWriteClasses(registry)` → WriteClassReport. Fails (`ok()==false`) when a generate-class tool keeps
SongWithApproval or File, or a host control is admissible to a role (classifyTool not Inadmissible).
Text form (`writeClassReportText`): one line per finding, `generate tool can change the song: <name>`,
`host control open to AI roles: <name>`, `not registered: <name>`.
