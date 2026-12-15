# Requirements review checklist: MG-3595

**Purpose**: Check spec, plan and contract against each other before implementation
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

- [x] CHK001 Every FR (001-012) has an acceptance scenario or SC that tests it (FR-001/002 → SC-003/SC-006, FR-003/005 → US1, FR-006/007 → US2 + SC-002, FR-008 → US3, FR-009 → SC-005 determinism, FR-010 → US2 locked lane, FR-011 → US4, FR-012 → US3.4)
- [x] CHK002 Each user story has Given/When/Then scenarios
- [x] CHK003 Every refusal code in the contract appears in the spec (FR-008, edge cases), and none redefines an F1 or MG-3573 code
- [x] CHK004 "fan_out" and the source event of a derived note are defined (FR-001, FR-006)
- [x] CHK005 The CLI exit codes in the spec, plan, tasks and contract agree ({0,1,2,3,4,5,7}: verdicts 0, usage 2, the shared workspace mapping otherwise)
- [x] CHK006 The MCP result cap and its effect on surface byte identity are stated (FR-011)
- [x] CHK007 Read-only, no provider, no network, no automatic resend or write: stated (FR-009) and the MCP tool is read only (contract)
- [x] CHK008 The equality definition (FR-004) matches design v2's row, and non-deciding fields are reported, not refused (FR-010)
- [x] CHK009 Out-of-scope items (text writer, MG-3589 hookup, F3, role tables) are named in the spec and the plan
- [x] CHK010 Qt-free core placement stated (plan decision 9, mg_core workspace module)
- [x] CHK011 Test names use core.*/cli.*/mcp.* prefixes, none governance.*/docs.* (plan, tasks T001)
- [x] CHK012 The corpus run is a development run with outputs outside the repo, and refusals stay in its denominator (SC-001, T015)
