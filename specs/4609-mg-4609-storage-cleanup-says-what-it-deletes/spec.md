# Feature Specification: Storage cleanup says what it deletes

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4609 (lost work; decision 446, dialogue B; research R155). Storage cleanup deletes candidate versions and branches
(src/workspace/service.cpp:1633-1637) while docs/guides/professional.md:146 says nothing is ever deleted from the history. Changing
cleanup's behaviour is the owner's call, so the default is to fix the text. Plain pages, outside Sphinx/MyST. Acceptance: the page and
the cleanup dialog say which versions and branches cleanup deletes, pinned by a test against the cleanup code; behaviour unchanged
unless the owner decides otherwise [planted: page says nothing is deleted].

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- `WorkspaceService::cleanupCandidates` (service.cpp:1614-1660) removes, in one transaction and only for the person, exactly the
  previewed plan: each chosen candidate's version (`deleteRevision`), its draft branch (`deleteBranch`) and the stored content only it
  used (`deleteBlob`), then writes one history.cleanup record.
- Only versions written by an assistant (author `agent:...`) on their own draft branch are candidates at all (storage_budget.cpp:193);
  the person's own versions never are.
- `previewCleanup` (src/workspace/storage_budget.cpp:200-223) refuses a candidate that is still used: another version on its branch
  (`not_alone`), the base of other work, a merge parent, a branch head or fork point elsewhere, a decision, a named version, a
  checkpoint, the newest version, and (unless the person confirms losing them) changes only this draft holds.
- Wrong text: professional.md:146 and :1037 "nothing is ever deleted from the history"; :164 and :1117 "Versions are not removed."
- The dialog (src/gui/storage_dialog.cpp:95) says "Removing a candidate is permanent. Undo and Restore version cannot bring it back."
  It does not say that the draft branch and the content go too.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Change the code or the text? → A: The text (ledger default). Cleanup's behaviour stays; changing it is the owner's call.
- Q: Guide wording? → A: Guide pages are documentation, changed in this feature:
  - :146 and :1037 → "In a song workspace every change is a version. Only **Tools > Storage and cleanup...** removes anything from the
    history, and only the assistant candidates you choose there."
  - :164 and :1117 "Versions are not removed." → "It removes each chosen candidate's version, its draft branch and the stored content
    only that candidate used. Your own versions, named versions, checkpoints, the newest version and versions other work builds on
    are never removed."
- Q: Dialog wording? → A: UI text needs the owner's yes. Proposed, **WAITING FOR OWNER**, added after the dialog's permanent line:
  "It removes the candidate's version, its draft branch and the stored content only it uses." Until the owner answers, the dialog
  stays as it is and AC-1's dialog half stays open.
- Q: How is the text pinned to the code? → A: One test runs a cleanup on a scratch workspace and checks that the version, the branch
  and the content-only blob are gone and that a named version and a checkpointed branch were refused; the same test reads
  professional.md and fails if "nothing is ever deleted" or "Versions are not removed" appears, or if the new sentence is missing.
- Q: Where does the pinning test live? → A: Beside the Qt-free storage test `core.workspace_storage_budget_standalone`, so it runs in the
  core build too; it gets the source folder from CMake to read docs/guides/professional.md (a guide page, not `manual/`, so the
  docs-system rule is kept).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The guide says what cleanup removes (Priority: P1)

**Why this priority**: a person who trusts "nothing is ever deleted" can lose a candidate they meant to keep.

**Independent Test**: a scratch workspace with two assistant candidates on draft branches, one named version and one checkpoint.

**Acceptance Scenarios**:

1. **Given** the guide, **When** read, **Then** no sentence says nothing is deleted or that versions are not removed, and the new
   sentences name the version, the draft branch and the content.
2. **Given** a cleanup of one candidate, **When** it runs, **Then** its version, draft branch and content-only blob are gone, and the
   guide's sentence matches what went.
3. **Given** a named version or a checkpointed branch in the selection, **When** previewed, **Then** it is refused (unchanged).

### User Story 2 - The dialog says it too (Priority: P2, waits for the owner)

1. **Given** the owner's yes, **When** the dialog opens, **Then** it shows the proposed sentence.

### Edge Cases

- A partly merged draft: the guide's existing paragraph (:1119-1120) stays; it already names the second question.
- Other pages that repeat the wrong sentence: the implementer searches docs/guides and docs/cli for "nothing is ever deleted" and
  "Versions are not removed" and fixes each the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: professional.md MUST say which things cleanup removes and which it never removes (Clarifications wording).
- **FR-002**: No guide page MUST say that nothing is deleted from the history or that versions are not removed.
- **FR-003**: The dialog sentence MUST wait for the owner's yes.
- **FR-004**: Cleanup's behaviour MUST stay unchanged.
- **FR-005**: A test MUST pin the guide text to a real cleanup (Clarifications).

## Success Criteria *(mandatory)*

- **SC-001**: 0 guide sentences claim that nothing is deleted (today 4).
- **SC-002**: The FR-005 test passes on the new text and fails on the planted old sentence.

## Assumptions

- Guide pages are plain Markdown outside Sphinx/MyST (CLAUDE.md docs rule).
- Nothing of MG-1171..1183 is touched (B10.5).
