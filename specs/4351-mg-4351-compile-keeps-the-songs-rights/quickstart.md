# Quickstart: MG-4351

`ctest --preset agent-ninja-release -R "mg_4351|cap_0229|plan_bridge|send_rights|mg_studio.*(workbench|mgl)"`

| Requirement | Test on the person's way | Planted fault that turns it red |
|---|---|---|
| FR-001, FR-002 | `backlog.mg_4351.ac01_declarations_stay`: two declarations; plan applied by `ws::compilePlan`, an accepted proposal, the composer's session, the agents' run, the MCP candidate; each with and without a locked track | the attach step doesn't call the function (today's code) |
| FR-001, FR-002 | `backlog.mg_4351.ac01_studio_plan_apply`: two declarations by the licence command of `midigenesis_ws`, then `studio plan apply`, list again | the same |
| FR-002 | `backlog.mg_4351.ac01_window`: Apply in the MGL editor; Load MGL plan with and without a song folder | `loadPlan` doesn't call the function |
| FR-001 | `backlog.mg_4351.ac02_line_and_mark`: a MIDI file with both, imported; every way; then a plan with another tempo | only the declarations are kept |
| FR-001 | `backlog.mg_4351.ac03_export`: package before and after; `referenceLicences` and the song data equal | the attach step doesn't call the function |
| FR-003 | the pinned hash tests, unchanged; one song without entries, byte for byte | an empty entry is written |
| FR-004 | `backlog.mg_4351.ac02_not_sent`: a plan request at a stand-in; no text of the entries in it; send-rights question as before | the entries are added to the request |
| FR-005 | `backlog.mg_4351.ac01_attach_step`: a base with the entries, a compiled song without | the attach step doesn't call the function |

FR-006 is checked by reading.
