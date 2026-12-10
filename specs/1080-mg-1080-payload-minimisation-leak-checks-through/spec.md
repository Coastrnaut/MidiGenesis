# Feature Specification: Payload minimisation and leak checks through the F10 scanner

**Feature Branch**: `round8/mg-1078-1101-paidroute` (group G18; spec folder `specs/1080-mg-1080-payload-minimisation-leak-checks-through`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1080 (Round 8, handle F39-C, group G18, wave 4, start X06; code may be drafted on the branch). Master plan
section R8F39 ("Redact wire logs; preserve no real spend during test") and acceptance R8F39-AC06 (leak: synthetic
token/path in errors; redact; no secret in log/manifest; adversarial long input bounded). Predecessors: MG-1031 (the
linear two-stage secret scanner behind `redactText`, `redactKey`, `redactSecrets`), MG-1078 (transport spy, which this
feature extends with a request recorder). Files: the redaction call sites on the provider path: the developer tool's wire
log, result and manifest writers (`tests/tools/real_validation.cpp`), the request audit (`src/ai/audit.cpp`,
`src/workspace/provider_audit.cpp`), the provider adapters' failure messages (`src/qt/claude.cpp`, `src/qt/llm.cpp`) and
the context builder (`src/ai/context_scope.cpp`).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Is the leak check a product command or a test helper? → A: A small Qt-free core helper (`leak_check`) that counts the
  scanner's findings in a text and reports file/line/kind; used by the tests only; the scanner itself is not changed.
- Q: Does an e-mail finding mean the planted address only? → A: Any e-mail address the scanner detects counts as a
  finding.
- Q: How is console output captured in the in-process tests? → A: stdout and stderr are redirected to temporary files for
  the duration of the command run, then scanned.
- Q: Are the studio adapters (`src/qt/claude.cpp`, `src/qt/llm.cpp`) exercised with network objects? → A: No; their
  error-message redaction is tested through their existing offline formatting paths and the mock adapter; no network
  object is created.
- Q: What length bounds apply to stored fields? → A: `failure_message` 400 bytes (today), request ids 128 bytes (today),
  every other free-text record field 2000 bytes; all cut after redaction on a UTF-8 boundary.

## User Scenarios & Testing *(mandatory)*

The users are the people whose work goes to a provider and the reviewers of run records. Everything a paid or local run
sends and writes must hold only what the consent names (the request text, a symbolic summary of the composition, tool
names and schemas) and never a credential, an e-mail address, a private path or a machine name, whatever the provider
or the tool returns.

### User Story 1 - Outgoing requests hold only the consented categories (Priority: P1)

A musician's project has a title, track names, a brief and tool results that may contain a private path, an e-mail
address or a pasted key. The request that leaves the computer holds the symbolic content with those values replaced, and
no machine metadata.

**Why this priority**: R8F39 privacy; the consent dialog promises the three data categories only.

**Independent Test**: a synthetic project and brief with planted fake values in every free-text field; the mock
transport records the outgoing requests; the scanner run over each recorded request finds no secret, e-mail or path.

**Acceptance Scenarios**:

1. **Given** planted values (fake `sk-ant-` key, fake bearer token, e-mail, `C:\Users\...` and `/home/...` paths, a UNC
   path) in the title, track names, section labels, brief and a tool result, **When** a mock full-song and a mock
   aisong run send their requests, **Then** every recorded request has zero secret, e-mail and path findings, and each
   planted value is replaced by its placeholder.
2. **Given** the same run, **When** the recorded requests are inspected, **Then** they contain no user name, host name,
   OS version, absolute output folder or file name of the project.
3. **Given** the session secret registered for the run (a fake key value), **When** a request text contains it in any
   form the scanner recognises (plain, split by an invisible character), **Then** it is replaced.

---

### User Story 2 - Records and logs never hold a secret (Priority: P1)

A provider or tool answers with an error that echoes a key, a token or a path. The wire log, the result, the manifests,
the checkpoint and the console output of the run hold the redacted text only, bounded in length, and still valid UTF-8.

**Why this priority**: R8F39-AC06 core.

**Independent Test**: a mock adapter whose failure messages, request ids, status texts and replies carry planted values;
after the run, every file in the output and work folders and the captured stdout/stderr are scanned.

**Acceptance Scenarios**:

1. **Given** a mock failure message holding a fake key and a private path, **When** the wire result line is written,
   **Then** `failure_message` holds placeholders, is at most 400 bytes and is valid UTF-8 (a cut never splits a
   character).
2. **Given** the run finished, **When** every file under the output and work folders and the captured console output
   are scanned, **Then** there are zero secret, e-mail and path findings, except the run's own output folder name where
   the tool prints it by design (listed in an allow table with the reason).
3. **Given** a model reply holding a planted key, **When** the reply is stored (checkpoint, stage evidence), **Then**
   the stored text is redacted; a reply that cannot be redacted (over the size bound) is withheld with a placeholder.

---

### User Story 3 - Long and adversarial input stays bounded (Priority: P2)

An error message, reply or tool result is very long or built to be slow. Redaction ends quickly, the stored text is
bounded and nothing is withheld silently.

**Why this priority**: R8F39-AC06 negative ("adversarial long input bounded").

**Independent Test**: 1 MB and 9 MB failure messages and replies with planted values at start, middle and end, and the
MG-1031 adversarial shapes.

**Acceptance Scenarios**:

1. **Given** a 1 MB failure message, **When** it is recorded, **Then** redaction takes under 2 s (optimised build), the
   stored message is at most 400 bytes, and no planted value appears.
2. **Given** a 9 MB reply, **When** it is stored, **Then** it is withheld as a whole with the withheld placeholder and
   the record says so (`withheld: true`).

### Edge Cases

- A planted value split across the 400-byte cut: the redaction runs before the cut, so no fragment longer than the
  scanner's minimum survives; the test plants a value straddling byte 400.
- Values in JSON-escaped form (`\u0073k-ant-...`) in a reply: the scanner's escaped-form rules apply (MG-1031).
- An empty message stays empty; a message of only a secret becomes only the placeholder.
- Request ids from the provider: redacted and bounded to 128 bytes (as `provider_audit.cpp` does today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every text field the paid route writes (wire dispatch/result/notice lines, `result.json`,
  `dry-run.json`, manifests, checkpoint entries, stage evidence, console output) MUST pass the F10 scanner (`redactText`
  with the run's registered session secrets) before it is written; key material MUST also pass `redactKey`.
- **FR-002**: Bounding MUST happen after redaction and MUST cut on a UTF-8 character boundary; bounds are
  `failure_message` 400 bytes, request ids 128 bytes, every other free-text record field 2000 bytes.
- **FR-003**: Outgoing requests MUST hold only the consented categories; every free-text field of the composition, the
  brief and tool results MUST pass `redactText` before it enters a request (today's context builder rule, extended to
  the brief and tool results in the developer tool path). Tool results count as part of the symbolic composition
  summary, one of the consent dialog's three data categories (request text, symbolic summary, tool names and schemas).
- **FR-004**: Outgoing requests MUST NOT hold user, host or OS names, absolute output paths or project file names.
- **FR-005**: The transport spy (MG-1078) MUST be able to record outgoing requests in tests (request text, system text,
  tool results; never sent anywhere).
- **FR-006**: A Qt-free leak-check helper (tests only) MUST scan files and captured console output with the scanner's detection counts (secrets,
  e-mails, paths) and report each finding with file, line and kind (never the value); an allow table lists accepted
  path findings with reasons.
- **FR-007**: Text over the scanner's size bound (8 MiB) MUST be withheld with the withheld placeholder and the record MUST say
  so.
- **FR-008**: Tests MUST use only planted fake values built by concatenation in the test source; no real key, credential
  store, environment variable or network.

### Key Entities

- **Recorded request**: the text of one outgoing request captured by the spy in a test.
- **Leak finding**: file, line, kind (secret, e-mail, path); never the matched value.
- **Allow table**: accepted findings (path kind only) with a reason each.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F39-AC06): 0 secret, e-mail or path findings across all recorded requests of the mock full-song and aisong
  runs with planted values in every field (at least 12 planted values, 5 kinds).
- **SC-002** (R8F39-AC06): 0 findings across every output file and the console output after a run whose mock provider
  echoes planted values in failures, ids, status texts and replies; allow-table entries only for the output folder name.
- **SC-003** (R8F39-AC06 negative): a 1 MB failure message is redacted and stored in under 2 s (Release) with at most 400
  bytes kept; a 9 MB reply is withheld and marked.
- **SC-004**: 100% of the stored bounded fields are valid UTF-8 in the test (including the straddling-cut case).

## Assumptions

- The scanner's detection is what MG-1031 delivers; this feature does not change its grammar.
- The context builder (MG-488) already minimises the composition; this feature checks it end to end and extends the
  same rule to the developer tool's brief and tool-result text.
- The output folder name may appear in console output by design (the operator needs it); it is the only allowed path.
