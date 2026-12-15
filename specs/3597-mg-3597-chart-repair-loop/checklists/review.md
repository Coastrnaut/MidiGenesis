# Review checklist: the chart repair loop, completed (MG-3597)

**Purpose**: requirement quality (CLAUDE.md lesson 2026-12-03). Written and checked after implement on 2026-12-15, not
before it as the lesson asks; every item is checked against the final spec, plan and contract.
**Created**: 2026-12-15
**Feature**: [spec.md](../spec.md)

- [x] CHK001 Every FR has a Given/When/Then or an edge case that tests it, and says what the code does (FR-001: the F3 repair cases stay; FR-002/003: US1, open sends including uncertain and cancelled outcomes; FR-004/005: US2; FR-006, FR-007, FR-009: US3 and edges; FR-008: US3, whole-song scope per plan decision 4; FR-010: edges; FR-011: cli cases; FR-012: plan Constitution Check)
- [x] CHK002 The delivered F3 scope is named, so the remainder is bounded (Context)
- [x] CHK003 "Open send" is defined (Clarifications) and its only exit is the person's close (FR-003)
- [x] CHK004 No resend: a close never sends, and a run refuses while a send is open (FR-003, SC-002)
- [x] CHK005 No prompt or reply text stored; hashes and sizes only (FR-002, SC-001)
- [x] CHK006 Budget units, defaults and the check before each send are stated (Clarifications, FR-004)
- [x] CHK007 Reserved and actual are kept apart (FR-005)
- [x] CHK008 "Whole rewrite" is defined by testable reply content (Clarifications, FR-007)
- [x] CHK009 Revision limits (instruction characters, 1..4 distinct blocks) are numbers (FR-006)
- [x] CHK010 What attempt 2 of a revision sends is stated (FR-009: the revised text's errors, no instruction)
- [x] CHK011 The pass allowance names its lane and value (Clarifications, FR-010)
- [x] CHK012 Surfaces named, and the excluded ones (AI verb panel, MCP) stated with the reason (Context, FR-011)
- [x] CHK013 Product-facing names (CLI options, event kinds, codes, outcomes) are listed (FR-011, Key Entities, contract)
- [x] CHK014 Qt-free, offline, captured replies only (FR-012, Assumptions)
