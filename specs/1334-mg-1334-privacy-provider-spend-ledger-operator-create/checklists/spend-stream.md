# Spend Stream Checklist: One spend stream per concurrent paid lane (MG-1334)

**Purpose**: Unit tests for the requirements of stream creation, isolation (ledger, lock, cap, key), preflight refusals,
run lock, old route, operator-only paid runs, safety and privacy
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are all four isolated parts of a stream (ledger, cap file, run lock, key label) named in one requirement? [Completeness, Spec §FR-003] — met: FR-003 names ledger, cap file, lock name and key label
- [x] CHK002 Are the contents of a new stream (record fields, cap file contents, empty ledger with its cap) specified? [Completeness, Spec §FR-001, Key Entities] — met: FR-001 (record, cap file, empty ledger with cap) and Key Entities (record fields)
- [x] CHK003 Is every creation refusal listed with what is written (nothing)? [Completeness, Spec §FR-002] — met: FR-002 lists eight refusals with codes, writing nothing (fixed in review)
- [x] CHK004 Are all preflight stream refusals listed with their codes? [Completeness, Spec §FR-006] — met: FR-006 lists stream_shared_ledger, stream_key_mismatch, key_fenced, over_stream_cap, stream_unreadable
- [x] CHK005 Are run lock requirements given for both `run` and `run-all`, including how run-all's entries run? [Completeness, Spec §FR-007, FR-011] — met: FR-007 (run and run-all) and FR-011 (entries with --stream-held yes)
- [x] CHK006 Does the spec state which part is operator-run and never done by an agent? [Completeness, Spec §Background] — met: Background 'Who runs what' and Assumptions (paid lanes owner/operator-run only)

## Requirement Clarity

- [x] CHK007 Is "streams folder" (the set over which keys are fenced) defined? [Clarity, Spec §Clarifications, Key Entities] — met: Key Entities 'Streams folder' (added in review) and Clarifications Q2
- [x] CHK008 Is the valid lane name format quantified? [Clarity, Spec §Edge Cases] — met: Edge Cases: 1-32 of lowercase letters, digits and -
- [x] CHK009 Is how a profile names its stream specified, and how the stream folder is found? [Clarity, Spec §Clarifications] — met: Clarifications Q1 (profile field stream; folder of the named spend journal)
- [x] CHK010 Is "the lock is held for the whole run" bounded by a start and end point? [Clarity, Spec §FR-007] — met: FR-007 now 'before it writes anything or runs its first step until it ends' (fixed in review)
- [x] CHK011 Is the cap comparison defined (profile cap vs cap file, strictly above refuses)? [Clarity, Spec §FR-006] — met: FR-006 'exceeds the stream's cap file' (equal passes, above refuses)

## Requirement Consistency

- [x] CHK012 Do the refusal codes agree between user stories, FRs, the data model and the contract? [Consistency, Spec §US2, FR-006, data-model.md, contracts/spend-stream.md] — met: creation codes FR-002 = contract create list; preflight and lock codes FR-006/FR-007/FR-011 = data-model (contract points there)
- [x] CHK013 Is the cap rule (written once, no raise) the same in Edge Cases, Key Entities and Clarifications? [Consistency] — met: Edge Cases, Key Entities, Clarifications Q3 and data-model all say written once, no raise
- [x] CHK014 Does the old route (FR-008) agree with SC-005 and US2 scenario 5? [Consistency, Spec §FR-008] — met: FR-008, SC-005 and US2 scenario 5 all say unchanged checks plus the stream_unregistered note

## Acceptance Criteria Quality

- [x] CHK015 Is the AC-1 planted failure (two streams writing one shared ledger) a measurable criterion? [Acceptance Criteria, Spec §SC-002] — met: SC-002 (refused before any step in 100% of planted cases, no file written)
- [x] CHK016 Can lock independence between streams be verified without a second process or a live run? [Measurability, Spec §SC-004, US3] — met: US3 Independent Test + FR-005 lock check; research R5 two-thread holder, no run
- [x] CHK017 Is the test name for AC-1 stated? [Traceability, plan.md] — met: plan Technical Context names backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg

## Scenario and Edge Case Coverage

- [x] CHK018 Are damaged or missing stream files covered (refused, not repaired)? [Edge Case, Spec §Edge Cases] — met: Edge Cases (stream_unreadable, nothing repaired automatically) and FR-006
- [x] CHK019 Is lock creation failure covered (refused, never unlocked)? [Edge Case, Spec §FR-007] — met: FR-007 stream_lock_unavailable and Edge Cases (never run unlocked)
- [x] CHK020 Is a crash while holding the lock covered, with the ledger's uncertain-request rule kept? [Recovery, Spec §Edge Cases] — met: Edge Cases (released at process end; uncertain requests stay booked, never resent)
- [x] CHK021 Is a stream inside a sealed folder covered? [Edge Case, Spec §Edge Cases] — met: Edge Cases sealed_boundary and FR-002
- [x] CHK022 Is the run-all entry started while the lock is free covered? [Edge Case, Spec §FR-011] — met: FR-011 stream_lock_not_held

## Safety, Privacy and Spend Rules

- [x] CHK023 Does the spec keep reservation before send, no automatic resend and no silent provider or key switch? [Spend rules, Spec §FR-009] — met: FR-009 and Edge Cases (no rolling onto another stream's key)
- [x] CHK024 Is it stated that only key labels are stored and secret-like values are refused? [Privacy, Spec §Edge Cases, FR-002] — met: Edge Cases 'Key labels only' and FR-002 key_secret_like/approval_secret_like
- [x] CHK025 Is zero outbound connection in tests, and mocks never counting as real models, stated? [Safety, Spec §FR-010] — met: FR-010
- [x] CHK026 Is it stated that the tooling authorizes no spend (the cap file records approval, it does not grant it)? [Spend rules, Spec §FR-009, plan.md] — met: FR-009 (never authorize spend) and plan Constitution Check (cap file records approval, does not grant it)

## Dependencies and Assumptions

- [x] CHK027 Is the scope bounded to registered evidence lanes, with studio and factory routes excluded? [Assumption, Spec §Assumptions] — met: Assumptions (mg_evidence registered lanes; API verb route and factory out of scope)
- [x] CHK028 Is the song-kind and lock-coverage question answered for this feature (guard/lock id rule)? [Assumption, Spec §Assumptions] — met: Assumptions 'Song kinds: not applicable' (no track/chord/note/region lock involved)
- [x] CHK029 Are shared files with sibling ids named? [Dependency, plan.md Shared with] — met: plan 'Shared with' (commands registry, run_preflight/run/runall, budget_journal.h read only; MG-1335/1336/1338)
