# Feature Specification: Factory CLI transmit check includes the system prompt; honest reached_model (MG-3719)

**Feature Branch**: `fix/mg-3719-factory-transmit`

**Created**: 2026-12-18

**Status**: Draft

**Predecessor**: MG-3654 (sheet system text per cell, amendment 006)

**Input**: User description: "The factory CLI route's transmit check compares only the user turn, while the Claude Code invoker sends the system prompt value, a blank line, then standard input; so every factory cell with a sheet system text is refused with factory.transmit_mismatch (X3 send stop 2026-12-19, 0 sent). Build the expected bytes exactly as the invoker builds the transmitted bytes; never drop the system text from the transmitted side (the studio's cli.preview_mismatch relies on it). reached_model is true only when the program actually started; model_served is set only when the stream reported a model. The dry-run outbound print shows the cell's system text."

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief): each question resolved with the recommended default, recorded as a reversible decision.

- Q: How should the dry run show the system text: one joined block or a separate block? → A: A separate block "cell N system text (exact bytes, between the lines)" printed before the existing outbound request block; the request block keeps its exact bytes, so existing readers and the plan output for cells without system text are unchanged (FR-007).
- Q: Does the honest `reached_model` rule change for the API and mock routes? → A: No; only the CLI route reports whether its program started. Other routes keep "a model or reported usage" (FR-004, Edge Cases).
- Q: Where is the "changed system text" refusal (AC-2) tested? → A: At the invoker with the factory route's own transmit check built from the planned request, plus the existing run-level `factory.request_changed` guard for an edited `system.txt` (Assumptions, User Story 2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A planned cell with a system text is sent (Priority: P1)

An operator plans a factory run whose arm pins a prompt sheet with a system text (the X3/X4 arms), approves the plan once, and runs it over the Claude Code CLI route. Each cell reaches the program and completes; the bytes the program receives are exactly the planned system text, a blank line and the planned request.

**Why this priority**: today every such cell is refused before it starts, so the owner-approved X3/X4 sends cannot run at all.

**Independent Test**: plan, consent and run one cell with the fake claude and a sheet that carries a system text; the cell is recorded as replied.

**Acceptance Scenarios**:

1. **Given** a planned cell with a system text and a fresh consent and usage reading, **When** the run sends it with the fake claude, **Then** the program starts and the cell's record shows state `replied`, `reached_model` true and the served model the stream reported (AC-1).
2. **Given** a planned cell without a system text, **When** it is sent, **Then** the transmitted bytes are the request alone and the cell completes as before.

---

### User Story 2 - Changed bytes are still refused before the start (Priority: P1)

The transmit check keeps its purpose: if the bytes about to reach the program differ from the planned request and system text in any way, nothing is started.

**Why this priority**: the check is the last guard of the "approve the plan once" rule (owner decision 201); fixing the false refusal must not weaken it.

**Independent Test**: build the factory transmit check from a planned request with system text S, then invoke the CLI with system text S' (S' differs from S); the run is refused with `factory.transmit_mismatch` and the program never starts.

**Acceptance Scenarios**:

1. **Given** a planned request with system text S, **When** the invoker is about to send system text S' or a changed request, **Then** the send is refused with `factory.transmit_mismatch` and the program is not started (AC-2).
2. **Given** a planned `system.txt` edited after the plan, **When** the run starts, **Then** it is refused with `factory.request_changed` before any send (existing guard, unchanged).

---

### User Story 3 - Records say honestly whether the model was reached (Priority: P2)

A researcher reading attempt records needs `reached_model` and `model_served` to reflect what happened: a refusal before the program started never claims a model was reached or served.

**Why this priority**: the X3 stop produced records that claimed the model was reached on cells that were never started.

**Independent Test**: refuse a send through the auth preflight (an API-key variable set) and through a transmit mismatch; both records show `reached_model` false, an empty `model_served` and 0 tokens.

**Acceptance Scenarios**:

1. **Given** an API-key variable in the environment, **When** a cell is sent, **Then** it is refused with `cli.api_key_env`, and the record holds `reached_model` false, `model_served` empty and 0 input and output tokens (AC-3).
2. **Given** a transmit mismatch, **When** the send is refused, **Then** the outcome holds `reached_model` false, no served model and 0 tokens (AC-3).
3. **Given** a started program whose stream reports a model, **When** the cell completes, **Then** `model_served` is the model the stream reported.

---

### User Story 4 - The dry run shows the system text (Priority: P2)

Before approving a plan, the operator reads the exact outbound text of cell 1 in the `factory plan` (dry run) output, including the system text when the cell has one.

**Independent Test**: plan a run whose cells carry a system text; the plan output prints the system text block of cell 1 between marker lines.

**Acceptance Scenarios**:

1. **Given** a cell 1 with a system text, **When** the operator runs `factory plan`, **Then** the output contains that system text, exactly, between marker lines, followed by the request text (AC-4).
2. **Given** a cell 1 without a system text, **When** the operator runs `factory plan`, **Then** the output is unchanged from today.

### Edge Cases

- A system text that ends with a newline: the composition is the system text as stored, a blank line ("\n\n"), then the request; no trimming on either side.
- An empty system text: the transmitted bytes are the request alone (no leading blank line), on both sides.
- A program that cannot be started (start failure): `reached_model` false, no served model.
- A started program whose stream ends without naming a model: `reached_model` true, `model_served` empty.
- Routes other than the CLI route (API, mock) keep today's `reached_model` rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The factory CLI route MUST compute the bytes it expects from the planned request with the same composition the CLI invoker uses for the bytes it transmits: the system text, a blank line, then the user turn; the user turn alone when there is no system text. One shared composition rule serves the invoker, the factory route and the studio preview.
- **FR-002**: The transmitted side MUST keep the system text; the studio route's `cli.preview_mismatch` check and its `sent_sha256` stay as they are.
- **FR-003**: Any difference between the expected and the transmitted bytes MUST refuse the send with `factory.transmit_mismatch` before the program starts.
- **FR-004**: For the CLI route, `reached_model` in the attempt record's bench part MUST be true only when the CLI program actually started, meaning its process was started successfully; a refusal before the start (argument checks, auth preflight, transmit check, send guard) and a start failure count as not started, whatever the stream or the configuration says.
- **FR-005**: For the CLI route, `model_served` MUST be the model the stream reported, and empty when the program did not start or the stream reported none; the pinned model is never recorded as served.
- **FR-006**: A send refused before the start (preflight, transmit mismatch, start failure) MUST record 0 input and 0 output tokens.
- **FR-007**: The dry-run (`factory plan`) output MUST print cell 1's system text, exactly, between marker lines, before its request text, when the cell has a system text; output for cells without one is unchanged.
- **FR-008**: The planned request bytes, system bytes, their sha256 values and the plan sha256 MUST NOT change; existing X3/X4 plans and consents stay valid.
- **FR-009**: The change MUST keep the route's existing rules: one call per send with no retry or automatic resend, no silent switch to another route or provider, consent before the first call, and no real provider call in any test (the fake claude stands in).

### Key Entities

- **Planned request**: a cell's frozen `request.txt` and optional `system.txt`, pinned by sha256 in `run.json`.
- **Transmitted bytes**: what the program receives: system text, blank line, standard input (or standard input alone).
- **Attempt record**: per-attempt `record.json` with `state`, `code`, `model_served`, `usage` and the bench part with `reached_model`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planned fake-claude cells with a system text reach the program and complete (0 false `factory.transmit_mismatch` refusals).
- **SC-002**: 100% of sends whose system text or request differs from the plan are refused before the start; the program start count stays 0 for them.
- **SC-003**: 0 records of refused-before-start sends claim `reached_model` true, a served model or any tokens.
- **SC-004**: The plan sha256 of an existing X3 plan folder is identical before and after the change.
- **SC-005**: An operator can read cell 1's full system text in the dry-run output without opening any file.

## Assumptions

- The test negative case (AC-2) is exercised at the invoker level with the factory route's own check, because inside a run the planned bytes and the request are read from the same pinned files; a changed `system.txt` is already refused earlier with `factory.request_changed`.
- `model_served` stays a string field; "no model_served" means the empty string, as other route records already use.
- Non-CLI routes keep their current `reached_model` rule (a model or reported usage).
- No real provider call is made by any test; the fake claude stands in for the program.
