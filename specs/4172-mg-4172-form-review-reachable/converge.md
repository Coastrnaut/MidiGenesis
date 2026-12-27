# Outside converge: MG-4172
Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g7 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
Skill result: the one finding is already task T023 (Phase 7, open) from the gate-2 outside converge; not appended again.
Re-read on 8d6b3e0d23: the chains below re-checked in this copy (studio_analyze_form_review.cpp:41-57, inspection_tools.cpp:262-274, :556,
studio_commands.cpp addAnalyzeFormReviewCommand); results now from join-r1-product.log (core.mg4172_form_review, cli.mg4172_form_review
and the list checks: tier_gate, Passed). The gap of gate 2 is still open: no test names the FR-007 codes.

Chains used below:
- CLI: `midigenesis_ws studio analyze form-review` (also `midigenesis_studio_core`): registered by
  `addAnalyzeFormReviewCommand(r)` src/cli/studio/studio_commands.cpp:285 -> row src/cli/studio/studio_analyze_form_review.cpp:86-93
  -> `cmdFormReview` :41 -> `inv.service.snapshot(branch)` :43 -> `orch::analyseForm(orch::buildSnapshot(project, env.constraints, ...))` :48
  -> `formReviewToJson` :56, text :57 (`textOf` :23-38); no-sections refusal :49-51, exit 5 src/cli/studio/studio_core.cpp:199.
- MCP: tool `score.form` registered src/mcp/tools/inspection_tools.cpp:556 -> `formReview` :262 -> `resolveTarget` :263 ->
  `analyseForm(buildSnapshot(shown, {}, 1, 0))` :266 -> result :270-274.

Gate tests (tier_gate, Passed on 8d6b3e0d23): CK = core.mg4172_form_review (tests/core_standalone/mg4172_form_review_check.cpp),
CL = cli.mg4172_form_review (tests/cli/studio/analyze_outputs/form_review_cli.cmake, the real executables), core.r7_form_score,
cli.r7_form_score; list checks cli.r6_toolsafety_audit, governance.r6_mcp_interop_structural (tier_fast,tier_gate),
mcp.stdio_modern, governance.r6_studio_catalog_docs, governance.r6_studio_cli_reference, governance.r6_cli_reference_complete,
governance.r6_studio_catalog_covers_entries, core.r6_studio_catalog_schema: all Passed.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | CLI chain above | yes | CK `commandEqualsLibrary` (schema, branch main, head revision), `commandReadsOnly` (text lines); CL (`--input`, `--project`, WS == CORE bytes) | Passed | text form "A  bar 1, 2 bars: theme", "A2  bar 5, 2 bars: return of A", "scheme: A B A", "climax: ..." | CK `commandReadsOnly`, CL (scheme:/climax: lines) | - |
| FR-002 | MCP chain above; not paged | yes | CK `mcpEqualsLibraryAndCommand`, `mcpCandidateIsReviewed` | Passed | tool description "Form review of a score" (inspection_tools.cpp:556) | mcp.stdio_modern via tools.catalog.txt:88 hash | - |
| FR-003 | studio_analyze_form_review.cpp:56; inspection_tools.cpp:273 | yes | CK text equality with the library oracle on both routes, `compareIsNotVacuous` | Passed | n/a | n/a | - |
| FR-004 | library form_specialist (bar, bars per section) via both chains | yes | CK `commandEqualsLibrary` (bars 1, 3, 5 of 2); CL (bar >= 1, bars >= 1) | Passed | as FR-001 text | CK | - |
| FR-005 | default RoleContext, no provider (:47-48, IT :266) | yes | CK provenance.calls 0, is_real_model false, empty commentary | Passed | summary "(offline, read only)" in the catalogue row :88 | catalogue checks (row present) | - |
| FR-006 | row `writes` null :89, side effect read :76; MCP read-only tool | yes | CK `commandReadsOnly`, `mcpNamesArePlain` (score hash unchanged); CL (every file SHA-256 before/after, branch made after) | Passed | n/a | n/a | - |
| FR-007 | no sections :49-51, exit 5 studio_core.cpp:199; other codes from the shared paths (studio_core.cpp:249 usage codes; src/cli_ws/studio_host.cpp:75-77; src/mcp/workspace.cpp:181) | yes | CK `commandRefusesNoSections` (exit 5, code, no review), `mcpFailures` (unknown_project, not_open, unknown_candidate, no_sections) | Passed | "the song has no sections; the form review needs at least one" | CK (code only) | test does not check it: `ws.service.branch` exit 2, `ws.cli.not_found`/`ws.cli.not_workspace` exit 3 on the command (CK :357-358 checks only "some code" through a stub store), and MCP `mcp.workspace.unknown_session`, `mcp.inspect.candidate_mismatch` |
| FR-008 | MG-920's command unchanged | yes | CL (`studio --help --json` lists both); core.r7_form_score, cli.r7_form_score | Passed | n/a | n/a | - |
| FR-009 | catalogue :66-82, tool list :556; no role subset | yes | cli.r6_toolsafety_audit (census.golden.json:2735), mcp.stdio_modern (tools.catalog.txt:88), governance.r6_studio_catalog_docs, governance.r6_studio_cli_reference, core.r6_studio_catalog_schema | Passed | catalogue summary :88 and output descriptions :70-75 | catalogue/census goldens | - |
| FR-010 | MCP `shown()` inspection_tools.cpp:265; CLI the song's own names | yes | CK `mcpNamesArePlain` | Passed | n/a | n/a | - |
| SC-001 | both chains | yes | CK `mcpEqualsLibraryAndCommand` (tool review == command review == library) | Passed | n/a | n/a | - |
| SC-002 | both chains | yes | CK `commandEqualsLibrary` (3 sections, theme/contrast/return, A B A, climax A2) | Passed | n/a | n/a | - |
| SC-003 | read-only chains | yes | CL (whole song folder hashed with `--project`; only -shm and an empty -wal allowed; no new version), CK (0 calls) | Passed | n/a | n/a | - |
| SC-004 | test requirement | n/a (test) | CK `compareIsNotVacuous` and the planted climax drop on each route; CL scheme removal | Passed | n/a | n/a | - |

## Gaps
1. FR-007: the named failure codes are produced by the shared paths but no gate test checks them for this command or
   tool: unknown branch (`ws.service.branch`, exit 2), missing folder (`ws.cli.not_found`, exit 3) and folder without a
   song workspace (`ws.cli.not_workspace`, exit 3) on `studio analyze form-review`; `mcp.workspace.unknown_session` and
   `mcp.inspect.candidate_mismatch` on `score.form`. Evidence: tests/core_standalone/mg4172_form_review_check.cpp:357-358
   (an unknown song through a stub store, "a code" only), :440-445 (three of the five MCP codes). Task T023. No flag.
