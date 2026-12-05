# Feature Specification: Round 5 integration and reconciliation (MG-643)

**Feature Branch**: `643-mg-643-round-5-integration-and-reconciliation`

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-643 Round 5 integration and reconciliation: Run the full gate and bring the ledger,
evidence index, handoff and final reconciliation up to date for Round 5. Acceptance: Every Round 5 record is pass or an
explicit owner hold; final reconciliation and handoff current; release stays on hold. Preserve existing functionality
and approved Round 4 decisions. Agent scope (the lead keeps ledger writes, the gate and records): a Round 5 handoff, a
Round 5 summary with owner checks in the final reconciliation (test-first), and a checker for the handoff structure
(every Round 5 ID with an allowed status; 'pass' only when the ledger says pass) registered as a docs CTest."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (owner instruction: work autonomously; no owner blocker involved).

- Q: Should the Round 5 handoff checker extend the existing Round 3/4 handoff checker or be a separate tool? → A: A
  separate checker for the Round 5 handoff (own CTest in a new Round 5 test file); the existing Round 3/4 handoff
  checker stays unchanged so earlier rounds' behaviour is preserved.
- Q: How does the checker decide whether a feature is "merged" without trusting git branch state? → A: By the
  feature's specification directory existing on the checked tree (merged features bring their spec directory to main);
  it never inspects branches.
- Q: Does the checker fail when the ledger has moved ahead of the handoff (a recorded pass still shown as merged)? →
  A: No; that is an information line (stale row), as in the Round 3/4 handoff checker; only claims ahead of the ledger
  fail.
- Q: Which Round 5 owner checks does the reconciliation list? → A: REAL-SONG-R5 (MG-642 sub-gate), BLIND-LISTENING-R5
  and PROMPT-AB-R5 (no ledger sub-gate, always owner-pending until the owner records evidence and a sub-gate is mapped).
- Q: Is MG-621 a ledger "blocked" record? → A: Not by this feature; the lead decides how it records MG-621. The handoff
  shows it as `owner hold` with the reason (held until the phrase_sentence redesign is merged); `owner hold` is
  accepted for any ledger state except pass-claims, which follow FR-003.

### Session 2026-12-04

Facts changed since the first session (close-out re-check; documented defaults, no owner blocker).

- Q: What is the Round 5 state at close-out? → A: The ledger records MG-612..MG-642 as pass (31 of 32, batch gates
  20261203T162753Z, 20261203T181655Z and 20261204T031622Z); MG-643 is the only open record. The owner froze the Round 5
  scope on 2026-12-04: MG-643 closes on what is merged, no further Round 5 feature is added.
- Q: Where do the handoff and reports live? → A: The engineering documents moved under `docs/lab/engineering/`: the
  handoff is `docs/lab/engineering/rounds/round5/handoff.md`, the reports are under `docs/lab/engineering/release/`.
- Q: Is MG-621 still an owner hold? → A: No. Its redesign and the owner's chord_snap addendum merged and MG-621 is
  recorded pass; its row says `pass` and the Owner holds section keeps an MG-621 line stating the hold was released
  (FR-005 still names it so the history stays visible).
- Q: Is MG-642 still a pending predecessor? → A: No. The real run ran under the 91.711733 USD hard cap and MG-642 is
  recorded pass with its real sub-gate, so the reconciliation derives REAL-SONG-R5 as passed.
- Q: What makes the handoff and the reconciliation "current"? → A: The handoff is current when the checker passes and
  every row matches the ledger state (no info line); the committed reconciliation is current when
  `final_reconcile.py check` reports OK. The MG-643 row stays `in progress` (one info line after the record) until the
  lead changes it at record time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner reads where Round 5 stands (Priority: P1)

The owner opens the Round 5 handoff after the campaign and sees, for every Round 5 identifier MG-612..MG-643, what it
delivered and its status (passed, merged and awaiting its record, waiting to be merged, or held), which items only the
owner can close (release hold, the real song production run under the spend cap, the held chord-aware melody engines,
the native screenshot review, blind listening) and how to resume.

**Why this priority**: The round cannot be closed honestly without one place that states what was delivered, what is
pending and what only the owner can do.

**Independent Test**: Read the handoff and compare each row with the ledger and the merged history.

**Acceptance Scenarios**:

1. **Given** a Round 5 feature is merged on main but not yet recorded, **When** the handoff is read, **Then** its status
   says merged with the record pending, never "pass".
2. **Given** a Round 5 feature is still on its branch, **When** the handoff is read, **Then** its status says pending
   merge and no result is claimed for it.
3. **Given** the ledger records a Round 5 feature as pass, **When** the handoff says pass, **Then** that is accepted.

---

### User Story 2 - Handoff claims are checked against the ledger (Priority: P1)

A checker reads the Round 5 handoff and fails when a Round 5 ID is missing or duplicated, when a status is outside the
allowed set, when an ID claims "pass" that the ledger does not record as pass, when a feature claims to be merged
without its specification directory on the tree, when a blocked or failed ledger record is hidden behind another
status, or when required owner holds, sections or resume commands are missing.

**Why this priority**: Prevents fabricated pass claims and silent loss of open work across sessions.

**Independent Test**: Run the checker on the live tree and its self-test (one injected defect per rule).

**Acceptance Scenarios**:

1. **Given** the handoff says "pass" for an ID the ledger records as pending, **When** the checker runs, **Then** it
   reports an error naming the ID.
2. **Given** the handoff drops one Round 5 ID, **When** the checker runs, **Then** it reports the missing ID.
3. **Given** the ledger has since recorded a pass the handoff still shows as merged, **When** the checker runs, **Then**
   it prints an information line (stale), not an error.

---

### User Story 3 - Final reconciliation summarises Round 5 (Priority: P2)

The final reconciliation report gains a Round 5 summary (MG-612..MG-643): state counts, open records, the Round 5
real-validation sub-gates, the Round 5 owner hands-on checks with a derived state, the release hold and a Round 5
result, following the Round 4 summary pattern.

**Why this priority**: The reconciliation is the release-facing record; Round 5 must be visible there the same way as
Round 4.

**Independent Test**: Unit tests on synthetic 643-ID repositories (incomplete while Round 5 records are pending,
complete once they pass, owner checks never counted as passed, missing mapped ID is an integrity error).

**Acceptance Scenarios**:

1. **Given** Round 5 records are pending, **When** the reconciliation is verified, **Then** the result is "incomplete"
   (not "fail") and the Round 5 summary lists them as open.
2. **Given** every Round 5 record passes, **When** verified, **Then** the Round 5 summary says complete, while owner
   checks without a passed sub-gate stay owner-pending.
3. **Given** a ledger without the Round 5 declaration, **When** verified, **Then** no Round 5 summary appears and the
   Round 4 behaviour is unchanged.

### Edge Cases

- Ledger without a Round 5 declaration (older checkouts, fixtures): no Round 5 summary; the handoff checker reports that
  the Round 5 handoff is not checked yet and passes.
- A Round 5 ID absent from the ledger while the ledger declares Round 5: the checker reports it.
- An owner check mapped to an ID missing from the ledger: integrity error (same rule as Round 4).
- A feature held by the lead or owner while its code is merged (MG-621 until 2026-12-04): status "owner hold" with the
  reason; once recorded pass the row says `pass` and the hold line says it was released.
- MG-643 itself: recorded by the lead last; the handoff shows it as in progress until then.
- The spend figure changes after writing: the spend ledger file (`.autonomy/evidence/real-runs-20261201/spend.jsonl`)
  stays authoritative; the handoff cites it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Round 5 handoff document MUST exist with sections Status, What changed in Round 5, Round 5 features,
  Owner holds, Known follow-ups, Resume, One-shot prompt for the next session and Future backlog.
- **FR-002**: The Round 5 features section MUST hold one table row per ID MG-612..MG-643 with name, status and a
  summary; status MUST be one of: `pass`, `merged, record pending`, `pending merge`, `owner hold`, `blocked`,
  `in progress`. Use conditions: `pass` when the ledger records pass; `merged, record pending` when the feature's
  specification directory is on the tree and the ledger does not yet record pass; `pending merge` when the feature is
  still on its branch (no result claimed); `owner hold` when the lead or owner holds the feature (reason stated);
  `blocked` when the ledger record is blocked or failed; `in progress` for the feature being worked on (MG-643 until the
  lead records it).
- **FR-003**: A row MAY say `pass` only when the ledger records that ID as pass; `merged, record pending`, `pass` and
  `owner hold` for a merged feature MUST have the feature's specification directory on the tree; a ledger record that
  is blocked or failed MUST be shown as `blocked` or `owner hold`.
- **FR-004**: A row whose ledger record has passed while the handoff shows another status MUST be reported as an
  information line, never an error (the lead keeps recording). The handoff is current when the checker passes with no
  information line; the committed reconciliation is current when its `check` command reports OK.
- **FR-005**: The Owner holds section MUST name the release hold OD-4, MG-642 with its USD hard cap, MG-621 (held, or
  its hold released), MG-609 and every Round 5 owner check key of the final reconciliation.
- **FR-006**: The Resume section MUST hold a fenced block with the resume commands, including the Round 5 handoff
  checker; the one-shot prompt MUST name CLAUDE.md, the ledger and the Round 5 plan and carry no attribution text.
- **FR-007**: Every backticked repository path in the handoff MUST exist; no e-mail address and no user-profile path.
- **FR-008**: The final reconciliation MUST add a Round 5 summary when the ledger declares Round 5: span, states,
  passed count, open records, real sub-gates, owner checks (owner-pending unless every mapped sub-gate is pass or
  not applicable with a note; a check with no mapped sub-gate is always owner-pending; a mapped ID absent from the
  ledger is an integrity error, rule R13, as in Round 4), release hold and a result.
- **FR-009**: The checker MUST have a self-test that detects at least one injected defect per rule R5H1..R5H8; both run as CTests in the
  docs/governance (Release-only) suites; the reconciliation's Round 5 summary MUST have its own unit tests.
- **FR-010**: Neither tool edits the ledger, creates tags or contacts a network service.

### Non-functional Requirements

- **NFR-001**: Standard library Python only, offline, read-only except the reconciliation's own report files.
- **NFR-002**: Existing Round 1..4 reconciliation output and tests stay unchanged: the existing Round 4, Round 3 and
  MG-301 reconciliation suites and the Round 3/4 handoff checker self-test pass without modification.
- **NFR-003**: Checker run time under 10 seconds on the live tree.

### Non-goals

- Running the gate, recording ledger states, regenerating the evidence index or owner review: lead-only steps after the
  last merge (listed as exact commands in the handoff and the evidence README).
- Any real provider run (MG-642 is the lead's, under the owner cap).
- Any change to C++ sources or the product.

### Key Entities

- **Round 5 handoff row**: ID, name, status, summary.
- **Round 5 summary**: span, states, open list, real sub-gates, owner checks, release hold, result.
- **Owner check (Round 5)**: key, title, mapped ledger IDs, procedure document, derived state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 32 of 32 Round 5 IDs appear exactly once in the handoff with an allowed status.
- **SC-002**: 0 "pass" claims for IDs the ledger does not record as pass.
- **SC-003**: The checker self-test detects every injected defect (at least 8 cases, at least one per rule R5H1..R5H8).
- **SC-004**: The Round 5 reconciliation tests pass on synthetic repositories; all existing governance and docs checks
  stay green.
- **SC-005**: The release stays on hold: no tag, release or publication.

## Assumptions

- The plan acceptance "every Round 5 record is pass or an explicit owner hold" is met by lead steps, not claimed here:
  the lead runs one gate on clean main with this feature merged and records MG-643 last; this work prepares the
  documents and tools and records nothing.
- At the close-out re-check (base `b55f8e41`, 2026-12-04) the ledger records 31 of 32 Round 5 IDs as pass; the
  handoff rows say `pass` for those and `in progress` for MG-643, which the lead changes at record time (the checker
  reports the stale row as an information line until then). At first writing (2026-12-03) no Round 5 record existed and
  merged rows said `merged, record pending`.
- Round 5 owner checks (documented default): REAL-SONG-R5 -> MG-642; BLIND-LISTENING-R5 (owner blind A/B listening with
  the preference loop) and PROMPT-AB-R5 (real prompt A/Bs) have no ledger sub-gate and stay owner-pending.
- Divergence: MG-643 was prepared before its predecessor MG-642 was recorded (lead rule: predecessors never block);
  MG-642 has since been recorded pass with its real sub-gate.
- Evidence: red/green logs, the close-out scratch-ledger proof and the lead's exact record-time commands are kept in
  `.autonomy/evidence/MG-643/` (README lists them).
