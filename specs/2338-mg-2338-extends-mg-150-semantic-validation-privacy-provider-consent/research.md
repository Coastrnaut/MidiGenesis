# Research: MG-2338

## R1 Model entry paths (audited against main adb051a866)
MGL becomes a score in two functions only: `mgl::compile` (a plan) and `mgl::applyTransaction` (a patch). Both run
`validateSemantics` before anything else is built: src/mgl/compiler.cpp `compileDocument` step 1, and `validatePlan` in
src/mgl/transaction.cpp after `replace_motif`, `revise_chord` and `adjust_track` (`regenerate_phrase` changes no plan).
No other code outside src/mgl builds a score from a plan (callers of `mgl::compile(` and `mgl::applyTransaction(` listed
with a search of src/).

| Path a model can take | Where | Route function | Tested as |
|---|---|---|---|
| MCP `mgl.compile_candidate`, song target | src/mcp/tools/authoring_tools.cpp compileSong -> workbench loadPlan | compile | compileToSong |
| MCP `mgl.compile_candidate`, session target | authoring_tools.cpp compileSession | compile | compileToSessionAndPatch |
| MCP `edit.preview`, `edit.apply` and the generator, melody and evolution tools that edit a session project | src/mcp/workspace.cpp createCandidate | applyTransaction | compileToSessionAndPatch (edit.apply) |
| MCP `workspace.create_song`, `workspace.revise_song` | src/mcp/workspace.cpp | compile, applyTransaction | createAndReviseSong |
| Role changes (specialists, lead composer) | src/orchestration/state.cpp stage | compile, applyTransaction | roleChanges |
| Autonomous loop, a model's reply | src/orchestration/autonomy/autonomy_loop.cpp realise (lint, then compile) | compile | autonomousLoop |

Out of scope, with the reason:
- `song.propose` and role proposals made of notes: a score, not MGL; there is no plan to validate. They pass the score,
  lock and envelope checks (T30, `test_mcp_role_tools`). The register sentence therefore says "MGL plan or patch".
- Read-only analysis (`mgl.validate`, `mgl.lint`, `edit.preview`): nothing reaches the score.
- MGL a person types or imports (CLI, editor, legacy import, studio MGL commands): the same two functions; T20 covers it.

Finding: no path lacks validation, so no product code changes. Alternative: validate inside recordReceipt (rejected:
receipts carry scores, not MGL; it would duplicate compile).

## R2 Tests the register may cite
`governance.threat_model` accepts explicit `add_test(NAME ...)` names and QtTest stems `tests/unit/test_*.cpp`
(threat_model.cpp header). Decision: T01 cites `backlog.r8_065.ac01`; T20 "Transactional MGL
patches" cites the all-or-nothing slots of `test_mgl_transaction` and `test_mgl_patch`; "MGL robustness fuzzing" cites
the adversarial and fuzz slots of `test_mgl_robustness` and `cli.r6_mgl_fuzz_modes`.

## R3 Planted faults
- V1 `compileDocument` skips validateSemantics -> ac01 fails (MG-150 reverted) on every compile path.
- V2 `validatePlan` in transaction.cpp accepts every plan -> ac01 fails on every patch path.
  (Two functions carry all paths, so these two reversions remove validation from each listed path.)
- V3 the register cites an unregistered test -> `governance.threat_model` fails.
- V4 the guide's threat-table row cites a test that is not a register test of that threat -> `docs.guide_privacy_security` fails.
