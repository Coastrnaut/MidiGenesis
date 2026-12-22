# Evidence: MG-3852 context-section routes

Slot 1, branch feat/g-splits-3, Release build (windows-msvc-ninja), offline; no provider was contacted.

## Tests (ctest --preset agent-ninja-release)
| Test | Result | What it shows |
|---|---|---|
| core.context_section_routes | pass | part alternatives and the native variant generator equal the library call with section 1; generator.apply (MCP) stores the library's notes and names context_section and context_window; codes regen.context_section (9, 3, 0) and regen.context_required; plain routes unchanged; a locked track refused with regen.locked and nothing stored |
| cli.studio_part_context_section | pass | `--context --context-section 1` names section 1 and its window; plain and `--context` alone have no context_section member; sections 9, 3, 0 exit 5 with regen.context_section, a section without --context exits 5 with regen.context_required, `x` exits 5 with studio.validation.part |
| gui.variant_context_section | pass | Alt+X / Alt+T and Tab reach the two controls; accessible names; the stored candidate equals the library's regeneration (section 1); failed rows show "(regen.context_section)" and "(regen.context_required)"; the defaults run the engine the host set; a provider engine disables the controls |
| test_variant_generation_panel, backlog.cap_0223.ac07_duplicate_take_try_another_seed | pass | existing slots unchanged |
| governance.interface_index, r6_test_honesty, r6_studio_action_audit, r6_cli_parity, r6_cli_reference_complete, r6_studio_cli_reference, r6_studio_catalog_docs, r6_studio_client_catalog, generated_staleness_labels, gate_core_step_dropped_list | pass | generated references regenerated with their tools |

## Planted faults
- A route that drops the chosen section: caught by the report (the CLI row has no context_section member, the MCP
  provenance has none, the library report reads section 0 with another window). In the fixture song section 1 and one
  bar of context happen to give the same notes, so the oracle is the report, not the note hash (noted in the test log).
- The CLI and MCP refusal codes: each wrong code fails its check.

## Goldens and generated files changed (regenerated with cmake/regen_generated.cmake, BUILD=OFF)
- tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md, studio-action-audit.json/.md,
  parity-report.md, interface-index.json, scripts/experiments/studio.py (api block): the two new flags of
  `part alternatives`; the IA row count 153 -> 154 and one playback row come from the slot 8 merge (actionRollSoundCues).
- tests/r6/mgl/fixits/results.json: regenerated after the slot 8 merge (MG-1412 codes added).
- tests/fixtures/mcp/interop/tools.catalog.txt (generator.apply line) and tests/resources/generated/mcp/tool-catalog.md
  (generator.apply row): the two new arguments; written by cmake/goldens_update.cmake CLASS=mcp and
  `midigenesis_mcp --print-catalog`. The mcp. suite (49 tests with the catalogue readers) passes.
- No other golden changed; routes without the options are byte-identical.

## Notes
- The studio keys are panel shortcuts named in the labels (mnemonics do not fire under the offscreen platform).
- A refused branch of the native engine is shown in the failed row as "failed: <message> (<code>)".
