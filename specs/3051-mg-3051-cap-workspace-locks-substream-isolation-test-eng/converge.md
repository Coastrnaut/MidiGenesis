# Converge: MG-3051 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is
another agent's. Test results from C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log: the three backlog.mg_3051.ac01_* cases,
core.regen_scope_standalone and core.regen_scope_oracle passed. No product code changed (T007). Outcome: gaps listed.

Product entry points that reach the code under test, src/generators/edit.cpp:563 regenerateRegion (stream root :624,
per-track stream keyed by the track id :658):
- MCP tool `generator.apply` with `context` or `context_section`: src/mcp/tools/generator_tools.cpp:619 (registration)
  -> :344 apply -> :377 context branch -> :383-387 track name to id -> :406 regenerateRegion -> :411-412 storeCandidate.
- Studio window, develop-idea panel accompaniment proposal: src/gui/develop_idea_panel.cpp:208 proposeRegeneration ->
  edit.cpp:791-793 regenerateRegion.
The tests call regenerateRegion directly (regen_isolation_check.cpp:72-82), not either entry point.

| Item | Product path | Registered test (assertion file:line) | Result |
|---|---|---|---|
| FR-001 same notes after renaming tracks and sections | edit.cpp:658 (stream keyed by id, no name read) | backlog.mg_3051.ac01_renamed_track_same_notes (tests/regen_scope.cmake:24, mode rename) regen_isolation_check.cpp:105, :108, :109, :111-112, :115 | met |
| FR-002 another seed differs, the first seed repeats, never vacuous | edit.cpp:624 | backlog.mg_3051.ac01_explicit_reseed_changes_notes (regen_scope.cmake:24, mode reseed) regen_isolation_check.cpp:125-127 | met |
| FR-003 basic arm: other tracks in the request do not matter | edit.cpp:658 | same test, regen_isolation_check.cpp:128 | met |
| FR-004 planted name-keyed regeneration rejected | test-local regenNameKeyed, regen_isolation_check.cpp:85-88 | backlog.mg_3051.ac01_planted_name_keyed_stream_rejected (regen_scope.cmake:24, mode planted) regen_isolation_check.cpp:138-139 | met as a test oracle; the product plant spec-handover/planted-MG-3051-stream-keyed-by-name.patch (edit.cpp:658 keyed by t.name) has no result line yet in plants-results.txt |
| FR-005 stored projects unchanged, existing regeneration tests pass | no product change (tasks.md T007) | core.regen_scope_standalone (regen_scope.cmake:13), core.regen_scope_oracle (regen_scope.cmake:28), both Passed in t2.log | met |
| SC-001 5 of 5 rename cases | as FR-001 | regen_isolation_check.cpp:105-116 | met |
| SC-002 seeds 7 and 8, repeat, bass alone equals bass with drums | as FR-002, FR-003 | regen_isolation_check.cpp:126-128 | met |
| SC-003 planted rejected 1 of 1, existing tests pass | as FR-004, FR-005 | as FR-004, FR-005 | met |
| US1/AS1, US1/AS2 | as FR-001 | regen_isolation_check.cpp:105-108, :114-115 | met |
| US2/AS1, US2/AS2 | as FR-002, FR-003 | regen_isolation_check.cpp:126-128 | met |
| Edge: a name another track had; a case-only rename | edit.cpp:658 | regen_isolation_check.cpp:110-112 | met |
| User path (template rule 1) | generator_tools.cpp:377-412 and develop_idea_panel.cpp:208 exist | none: no test runs `generator.apply` or the panel with a renamed track | gap: the oracle runs below the entry points |

Seven fields for the acceptance that stores something (the MCP route stores a candidate):

```
PATH   MCP tool: generator.apply {session_id, project_id, base_revision, track, from_bar 5, to_bar 8, seed 7, strategy, context true}
INPUT  the same project before and after renaming the track and the section
SEES   the candidate id; the candidate's fresh notes in bars 5-8
STORED one workspace candidate per call (generator_tools.cpp:411-412); the project is not changed
KILL   not applicable: no paid send; the candidate is written once per call
NOT    a name-keyed stream (planted-MG-3051-stream-keyed-by-name.patch) must give different notes after the rename
TEST   none through this PATH; backlog.mg_3051.ac01_* (gate tier) call edit::regenerateRegion directly. Gap.
```

cli.group5_midi_export_e2e does not cover this id. Open task: T008 (an honesty-reasons entry if the core filter drops
these tests) is not done; no honesty file names these tests yet.

Counts: 11 met, 1 gap (no user-path test through generator.apply or the develop-idea panel).
