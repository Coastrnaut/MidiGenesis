# Feature Specification: GEN adapter b, G3 read-only context and G4 refusals

**Feature Branch**: `round8/specs` (spec folder `specs/1146-mg-1146-gen-adapter-b-g3-read-only-context`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1146 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "GEN adapter",
slices G3 and G4; research table row B2; priority P1; batch S1). Scope as drafted: "G3 consumes MG-1133's validated
read-only snapshot (no extra optional schemas); G4 ReadOnly enforcement and transitive-metric (scoring) refusal; no
hidden tool-only constraint." Acceptance as drafted: `gen.readonly_context`: planted mutating handler and transitive
metric call refused with codes; hidden-state, stale and other-cell snapshot refused; spy = 0. Research sources
(research/paper): b85-r6-research-input.md §6.3 conditions 2-4 (draft-safe or stateless reads, read or propose side
effects only, no direct or indirect metric leakage), steer 93335f23b T07 and the GEN agreement ("transitive read-only/no
oracle"). Predecessor: MG-1145 (G1 census, G2 caps); MG-1133 supplies the validated read-only snapshot and the
identical canonical facts for both arms.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Is "read-only through every call" proven by declarations or checked while the tool runs? → A: Checked while it
  runs: a guard active during every GEN tool call refuses any write or guard-family metric call that any reached handler
  makes. Declarations (side effect, metric families) only feed the census; the run-time guard decides.
- Q: Research's b85 §6.3 allows "read or propose" side effects; may propose-class tools be offered? → A: No, read-only
  only in this feature (the conservative choice; steer says "ReadOnly"). Offering propose-class tools needs a new MG id
  and a research ruling.
- Q: Where does the guard-family metric list come from, and what if it is missing? → A: From one versioned list file in
  the frozen protocol package, named by path and sha256 in the run settings; if it is missing or its hash differs, the
  GEN route refuses to start (exit 7, nothing sent; exit code per the lead decision below). Tests use a planted list.
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table, as in MG-1145: a missing guard-list
  option is a usage error (exit 2); a guard list that is missing on disk, unreadable, mismatched, malformed or names an
  unknown family is a refusal (exit 7, `gen.guard_list_invalid`); a census with a failed `gen.hidden_constraint`
  check exits 5; 1 is only an internal error. This replaces the earlier exit 2 for list refusals and exit 3 for the
  failed census check. Quiet windows and protected roots are MG-1145's guard (the machine-wide marker file
  `.claude/worktrees/build-tokens/quiet-window` and `protected-roots.txt`); this feature adds none.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who needs the T arm's tools to read the song without changing it and without leaking
the study's guard metrics, and the engineering lead, who must prove both before a paid send. Today tool side effects
are declared in the registry (`SideEffect::ReadOnly` and others), but nothing checks what a handler calls in turn, and
the harness score readers bind to a base snapshot chosen by the harness, not to a validated per-cell snapshot.

### User Story 1 - Tools read only the validated snapshot of their own cell (Priority: P1)

Every GEN tool reads the read-only snapshot MG-1133 validated for the current cell and window, and nothing else.

**Why this priority**: G3; a tool that sees other state gives T information P+ does not have.

**Independent Test**: `gen.readonly_context`: planted calls with a hidden-state snapshot, a stale snapshot (older
revision) and another cell's snapshot are each refused with a named code; the spy counts 0 sends.

**Acceptance Scenarios**:

1. **Given** a window job with its validated snapshot, **When** a tool runs, **Then** it receives that snapshot only,
   identified by its cell, window and revision hash.
2. **Given** a snapshot whose revision hash differs from the validated one, **Then** the call is refused with
   `gen.context_stale` and the model gets the refusal text.
3. **Given** a snapshot from another cell, **Then** the call is refused with `gen.context_other_cell`.
4. **Given** a snapshot carrying state not in the validated facts (planted hidden field), **Then** the call is refused
   with `gen.context_hidden_state`.

---

### User Story 2 - Only read-only tools run, checked through every call they make (Priority: P1)

A tool runs only if its declared side effect is read-only, and if every handler it calls in turn is read-only too. A
handler that would write, propose to the project, export, or reach a file, shell or network is refused.

**Why this priority**: G4, first half; b85 §6.3 condition 3.

**Independent Test**: planted mutating handler (declared read-only but calling a write handler) is refused with
`gen.not_read_only` naming the inner handler; spy 0; the song revision is unchanged.

**Acceptance Scenarios**:

1. **Given** a tool declared with any side effect other than read-only, **Then** the census marks it not offerable and
   a call is refused with `gen.not_read_only`.
2. **Given** a read-only tool whose handler calls a write handler, **When** it is called, **Then** the inner call is
   refused, the outer call fails with `gen.not_read_only` naming both handlers, and the song revision hash is unchanged.

---

### User Story 3 - No metric reaches the model, directly or through another tool (Priority: P1)

A tool is refused if it, or anything it calls, computes a scoring metric of the study's guard families.

**Why this priority**: G4, second half; metric leakage would make the T arm's check circular (b85 condition 4).

**Independent Test**: planted transitive metric call (a read tool that calls a metric function) is refused with
`gen.metric_leak`; `metrics_catalog` and `evaluate_*` are never offered.

**Acceptance Scenarios**:

1. **Given** a tool that calls a scoring metric through a helper, **When** it runs, **Then** the call is refused with
   `gen.metric_leak` naming the metric family, and no metric value is returned.
2. **Given** the census, **Then** each tool lists the metric families its handler may call (none for offerable tools).

---

### User Story 4 - No rule is known only to the tools (Priority: P2)

Every constraint a GEN tool enforces on a draft is also stated in the shared facts that both arms receive.

**Why this priority**: "no hidden tool-only constraint"; otherwise T learns a rule P+ cannot see.

**Independent Test**: the census lists each tool's enforced constraints; a check compares them with the shared facts
text and fails on a planted constraint that appears only in a tool.

**Acceptance Scenarios**:

1. **Given** a tool that enforces a constraint missing from the shared facts, **Then** the census check fails naming it.

### Edge Cases

- A tool with no state (pure function of its arguments): allowed, listed as stateless.
- A refused call inside the tool loop: the model receives the refusal text; the refusal counts as a tool call and the
  loop continues within its turn bound.
- The MG-1101 final turn has no tools, so no G3/G4 check applies to it.
- Snapshot validation itself fails at window start: the window does not start; the outcome follows MG-1134.
- No new optional schema properties are added to any tool for context passing (counts stay within MG-1145's caps).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every GEN tool call MUST receive exactly the read-only snapshot MG-1133 validated for the current cell and
  window, identified by cell, window and revision hash, and no other song state.
- **FR-002**: Context passing MUST NOT add optional schema properties to any tool.
- **FR-003**: Calls with a stale, other-cell or hidden-state snapshot MUST be refused with `gen.context_stale`,
  `gen.context_other_cell` or `gen.context_hidden_state`.
- **FR-004**: Only tools declared read-only MAY be offered (propose-class tools are out of scope); a guard active during
  every GEN tool call MUST check at run time that every handler reached from it (including work it hands to another thread) is read-only, else the call is refused with `gen.not_read_only` naming the handlers, and no state changes. The refusal fails
  closed: it replaces the outer tool's result even when the handler caught the inner refusal and returned normally.
- **FR-005**: No tool and no handler reached from it MAY compute a guard-family scoring metric (the run-time guard
  checks it; the families come from the protocol's versioned list file, pinned by path and sha256, and a missing,
  mismatched or malformed list, or one naming an unknown family, stops the GEN route before any send with exit 7 and
  `gen.guard_list_invalid`); such a call MUST be refused with `gen.metric_leak` naming the family; `metrics_catalog` and `evaluate_*` MUST never be offered.
- **FR-006**: The census (MG-1145) MUST list per tool its snapshot read, the metric families its handler may call and the
  constraints it enforces.
- **FR-007**: A check MUST fail with `gen.hidden_constraint`, naming the tool and the constraint, when a tool enforces a
  constraint not present (byte for byte) in the shared facts both arms receive; the census reports the failure and a
  run whose census fails does not start.
- **FR-008**: A refused call MUST return the refusal text to the model and count as a tool call; nothing is sent beyond
  the turn bound.
- **FR-009**: All tests MUST use planted handlers and snapshots, the mock adapter and the transport spy (0 real sends).
- **FR-010**: Runs without the GEN route MUST be byte-identical to the build before this feature; the guard and the
  checks run only on the GEN route and in `real_validation gen-census`.

### Key Entities

- **Validated snapshot**: MG-1133's read-only song state for one cell and window, with its revision hash.
- **Handler chain**: the handlers reached from one tool call.
- **Guard-family metric**: a scoring metric of a family the study uses as a guard (list frozen in the protocol).
- **Tool-only constraint**: a rule a tool enforces that the shared facts do not state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted snapshot cases (stale, other cell, hidden state) are refused with their codes; 0 sends.
- **SC-002**: The planted mutating handler is refused and the song revision hash is unchanged.
- **SC-003**: The planted transitive metric call is refused and returns no metric value.
- **SC-004**: The planted tool-only constraint fails the census check; the real tool set passes it.
- **SC-005**: Existing tool-loop and fullsong tests pass unchanged.

## Assumptions

- The snapshot, its validation and the shared facts come from MG-1133; this feature consumes them.
- The list of guard-family metrics is frozen by research in the protocol package; engineering reads it from that file.
- Replay, the complete mock F16 and receipts are MG-1147.
