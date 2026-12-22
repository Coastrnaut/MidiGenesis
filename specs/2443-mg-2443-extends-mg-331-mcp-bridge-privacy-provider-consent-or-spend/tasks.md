# Tasks: An assistant's merge never changes the person's song consent (MG-2443)

**Input**: Design documents from `specs/2443-mg-2443-extends-mg-331-mcp-bridge-privacy-provider-consent-or-spend/`
**Tests**: requested by the spec (FR-006: `backlog.r8_170.ac01`).

## Phase 1: Setup

- [X] T001 Write the harness in tests/mcp/mg2443_consent_merge_check.cpp: an in-memory song (MemoryWorkspaceStore) with main and an "idea" branch changed on a different bar, a ConsentStoreFile at an explicit path in a fresh temporary folder (never the per-user default), and an McpServer with registerSongWorkspaceTools plus registerSongMergeTools, project.mutate granted and songMergeTarget "main"

## Phase 2: Foundational

- [X] T002 In the same file, record mock and replay consents with recordSongConsent (actor "cli", fixed UTC time) and snapshot the two grants, the anchor and the store file bytes

## Phase 3: User Story 1 - Consent survives a merge and a reopen (P1)

- [X] T003 [US1] Apply song.merge (from idea into main, base_revision = main token, apply true), check the merge revision is main's head, reopen with WorkspaceService::open on the same store, and require findSongConsent(allowImport=false) for mock and replay to equal the snapshot field by field (project, anchor, scope, actor, recordedAt, source) and the store bytes to be identical
- [X] T004 [US1] Second fixture: save an assistant candidate with saveCandidate, apply song.promote into main with its hash and token, reopen, same comparison
- [X] T005 [US1] Refused merges (a stale token from the idea branch; into "idea") leave grants and bytes unchanged; a fixture song without consent has no grant after merge and reopen
- [X] T006 [US1] Planted fault: after the reopen, set the song's consent anchor view preference (studio.consent/anchor) to another 32-hex value; the same oracle must fail; print "planted fault (anchor changed): caught"

## Phase 4: User Story 2 - No consent tool (P2)

- [X] T007 [US2] tools/list with and without the merge grant: no tool name contains "consent"; song.merge with an extra "consent" field is refused and main head and store bytes are unchanged

## Phase 5: Polish

- [X] T008 Register `backlog.r8_170.ac01` (mg_core_tests mg2443_consent_merge_check, links mg_mcp, PASS_REGULAR_EXPRESSION "mg2443_consent_merge_check: OK", TIMEOUT 300) in tests/privacy_provider_r7.cmake, inside `if(TARGET mg_mcp)`, and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv in sorted position
- [X] T009 Build mg_core_tests and run `^(backlog\.r8_170\.ac01|mcp\.r6_promote_merge)$`; record results here; if a comparison fails on the unchanged product, fix the product where it points and add a task

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Implementation Strategy

MVP is US1 (T001-T006); US2 adds the tool-list guard in the same program.

## Results

- `backlog.r8_170.ac01` and `mcp.r6_promote_merge`: 2/2 pass. The unchanged product already keeps the consent (no product
  change): mock and replay grants, the anchor and all 612 store bytes are identical after the merge and the reopen, and after
  a promotion and a reopen; refused merges and a "consent" argument change nothing; a song without consent gains none; no
  tool name contains "consent". Planted anchor change: caught.
