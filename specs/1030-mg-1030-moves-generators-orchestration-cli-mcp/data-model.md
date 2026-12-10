# Data model: MG-1030

Formats of move-map, blockers, consumers and the allow list: MG-1029 data-model.md (unchanged). Blocker kinds include
`checked-doc` (a research-owned reference document whose source paths a CTest verifies, MG-1029 FR-006) and
`experiment-input` (a file under `scripts/experiments/` that names the source path). `evidence/stay-list.tsv`
(`path	reason`) lists every source of the four subsystems left outside a capability folder (SC-003).

## Move map (planning; re-verified at implement)

| folder | files |
|---|---|
| generators/engines | algorithmic_form, canonic_forms, dynamical_systems, graph_composition, integer_sequences, math_engines, minimalism_phase, reaction_automata, spectral_mappings, stochastic_phrases (.cpp) |
| generators/textures | accompaniment_textures, arpeggio_extensions, bass_interaction, expression_generation, groove_algorithms, instrument_idioms, orchestration_textures, percussion_composition (.cpp) |
| orchestration/specialists | bass_, counterpoint_, expression_, form_, genre_, harmony_, melody_, percussion_, revision_, rhythm_, transition_specialist.cpp, specialist_stage.cpp, specialist_util.cpp, specialist_util.h, lead_composer.cpp, theorist.cpp |
| orchestration/autonomy | autonomous_mode, autonomy_faults, autonomy_log, autonomy_loop, autonomy_select, autonomy_stop (.cpp) |
| orchestration/candidates | candidate_annotations, candidate_branch, candidate_browser, candidate_export, candidate_note_diff, candidate_rejection, candidate_store (.cpp) |
| orchestration/tasks | task_assignment, task_conflicts, task_dag, task_lifecycle, task_timeline_events (.cpp) |
| orchestration/roles | role, role_catalog_view, role_configuration, role_context, role_task_cards, role_tool_session, role_tools (.cpp) |
| orchestration/variants | variant_jobs, variant_ranking (.cpp) |
| cli/studio | every `studio_*.cpp` and `studio_*.h` of src/cli, and `studio_sources.cmake` |
| mcp/tools | arrangement_, authoring_, critique_check_, edit_, evaluation_, evolution_, export_, generator_, harmony_, inspection_, melody_, mgl_, rhythm_, role_, song_workspace_, workspace_tools.cpp, tool_support.h |
| mcp/protocol | protocol, server, schema_pattern, schema_validator (.cpp) |

Stay at the root (reason in blockers.tsv or "no cluster"): generators catalog, catalog_integration, melody_search,
transition_generation, song, rhythm_arrangement, edit and the remaining single-purpose files; orchestration critique
family and remaining files; cli legacy sources; mcp main, resources, catalog, tool_registry, host_config,
permissions, quotas, role_ingestion, music_context(.h), workspace; `src/mcp/studio/` unchanged.

## Walkthrough records

- `evidence/walkthrough-prompt.md`: the prompt as given (no file or function names).
- `evidence/walkthrough-notes.md`: the reviewer's answer verbatim, with stage, file, function per stage.
- `evidence/walkthrough-dispositions.tsv`: `finding	kind	disposition	owner` with kind hidden-state|indirection|naming|
  other and disposition fixed-comment|fixed-doc|follow-up.
