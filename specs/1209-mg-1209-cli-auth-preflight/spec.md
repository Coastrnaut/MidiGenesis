# Feature Specification: MG-1209 CLI auth preflight

**Feature Branch**: `feat/mg-1205-1209-cli-adapter` (group A of the Claude Code CLI experiment backend, MG-1205..1209)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger entry MG-1209 (predecessor MG-1206). Scope: refuse to start when ANTHROPIC_API_KEY or another API-key
variable is set (it would bill the API instead of the subscription); log the auth mode at cell start; never read
credential files. Acceptance: with a planted API-key variable the backend refuses before launching; without one it
launches and logs the auth mode. Sources: research amendment v2 (research/paper f663de224) section 3 (auth preflight:
ANTHROPIC_API_KEY, ANTHROPIC_AUTH_TOKEN and apiKeyHelper unset; log "auth: subscription"), gap analysis feature A5.

## Clarifications

### Session 2026-12-11

- Q: Which environment does the preflight check: the one MidiGenesis runs in, or the filtered one given to the child? → A: Both inputs that could reach the child before filtering: the parent environment (the invoker's environment source) and the caller's extra variables. The child filter of MG-1206 stays as a second guard.
- Q: Should the preflight run once per lane or before every cell? → A: Before every cell, inside the invoker, so no run can start without it; the executable hash is cached by path, size and modification time so repeated cells do not re-read an unchanged file.
- Q: Does a refused preflight count as a failed cell? → A: No; it is a refusal before start (the cell is not started, no record of a run, nothing resent), reported by the lane; it never switches key or backend (Q4).
- Q: Where do the auth mode and the binary hash appear when the provider configuration leaves them empty? → A: The invoker returns them with every run result, and the cell record uses the run's values whenever the configuration's are empty.

## Background

Claude Code chooses how it authenticates by itself. When an Anthropic API key or token variable, a third-party cloud
switch (Bedrock, Vertex, Foundry) or a base-URL override is present in its environment, it uses that and the run is
billed to an API account (or sent elsewhere) instead of the person's subscription. MG-1206 already keeps such
variables out of the child's environment; this feature adds a preflight that refuses the whole run when such a variable
is present in the environment MidiGenesis itself was started with, so the person notices the setting instead of the run
silently depending on the filter, and it records how the run authenticates.

Names used below:
- **API-key variable**: an environment variable that would make Claude Code authenticate or route other than through the
  subscription: ANTHROPIC_API_KEY, ANTHROPIC_AUTH_TOKEN, ANTHROPIC_BASE_URL, ANTHROPIC_BEDROCK_BASE_URL,
  ANTHROPIC_VERTEX_BASE_URL, ANTHROPIC_FOUNDRY_BASE_URL, CLAUDE_CODE_OAUTH_TOKEN, CLAUDE_CODE_USE_BEDROCK,
  CLAUDE_CODE_USE_VERTEX, CLAUDE_CODE_USE_FOUNDRY, AWS_BEARER_TOKEN_BEDROCK, and any variable whose name starts with
  ANTHROPIC_ and ends with _KEY or _TOKEN. Names are compared without case.
- **auth mode**: the text recorded per cell: `subscription (no API-key variables set)` when the preflight passes; the
  init event's `apiKeySource` is checked after the run by MG-1207 (`cli.api_key_source`).
- **preflight log line**: one line per cell start: `claude-cli preflight: auth=<auth mode>; cli_version=<text>;
  binary_sha256=<hex>; api_key_variables=none`.

## Owner rulings that apply (2026-12-11 ~17:40 EST via the PM, verbatim "yea approved as recommended")

- **Q2**: the cell record logs the CLI host and the auth mode. Here: the auth mode, CLI version and binary hash go into
  the provider configuration and from there into every cell record (MG-1208).
- **Q6**: never read, copy or log Claude Code's stored credentials. Here: the preflight reads only environment variable
  names (never values) and the executable's bytes for its hash; it opens no file in the user's Claude folder or the
  system credential store, and a source scan test guards that.
- **Q4**: the last-key refusal rule stays: a refused preflight never switches to another backend or key; it stops the
  cell with a typed failure the lane reports.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refuse when an API-key variable is set (Priority: P1)

**Why this priority**: a run billed to an API key would break the subscription arm and could spend money (Q3, Q5).

**Independent Test**: plant ANTHROPIC_API_KEY in the environment given to the preflight; the run refuses and the fake
is never started.

**Acceptance Scenarios**:

1. **Given** an environment with ANTHROPIC_API_KEY set (any value), **When** a CLI run is asked for, **Then** it fails
   with `cli.api_key_env` (policy refused), the message names ANTHROPIC_API_KEY and never the value, and no process is
   started.
2. **Given** each other API-key variable alone, **Then** the same refusal names that variable.
3. **Given** several API-key variables, **Then** the message names all of them in sorted order.
4. **Given** a variable with an empty value (for example `ANTHROPIC_API_KEY=`), **Then** it still counts as set.

---

### User Story 2 - Log the auth mode and identity when clean (Priority: P1)

**Acceptance Scenarios**:

1. **Given** an environment without API-key variables, **When** the preflight runs for the fake, **Then** it passes
   with auth mode `subscription (no API-key variables set)`, the CLI version text and the executable's SHA-256, and
   produces the preflight log line.
2. **Given** a passing preflight, **When** the run starts, **Then** the run result carries the auth mode and the log line,
   and the provider's cell record carries the auth mode (MG-1208).

---

### User Story 3 - Never touch stored credentials (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the source files of the CLI backend, **When** they are scanned, **Then** none names a Claude Code credential
   location (`.credentials.json`, `.claude.json`, `claude-api.txt`) or a credential-store call.
2. **Given** a preflight refusal or pass, **Then** no output, record or message contains a variable's value.

### Edge Cases

- Unrelated variables containing KEY (for example `MY_TOOL_KEYBOARD`) are not API-key variables unless they match the
  rule; MG-1206's broader credential filter still keeps them out of the child when their names look like credentials.
- The executable does not exist or cannot be read: preflight fails with `cli.binary_unreadable` (nothing started).
- `apiKeyHelper` lives in Claude Code settings, not the environment; the isolation flags (`--setting-sources
  project,local` in an empty cell folder) keep user settings out, and MG-1207's `apiKeySource` check refuses a run that
  used one anyway.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preflight MUST take the parent environment and the caller's extra variables as name/value pairs and list every API-key variable by name
  (sorted, without case-sensitive duplicates), never reading or returning values.
- **FR-002**: When any API-key variable is present, the preflight MUST fail with `cli.api_key_env` (policy refused)
  naming the variables; the invoker MUST run the preflight after its argument checks and before creating the cell folder or
  starting anything, and start nothing on failure (order in contracts/preflight.md).
- **FR-003**: When none is present, the preflight MUST return auth mode `subscription (no API-key variables set)`.
- **FR-004**: The preflight MUST compute the SHA-256 of the executable file (cached by path, size and modification time)
  and fail with `cli.binary_unreadable` when it cannot be read.
- **FR-005**: The preflight MUST produce the preflight log line (format in Names) and the invoker MUST return it with the
  run result; the line holds no variable value.
- **FR-006**: The auth mode, CLI version and binary hash MUST be available to the CLI provider configuration so every
  cell record carries them (MG-1208 FR-007).
- **FR-007**: No source file of the CLI backend may name a Claude Code credential file or the system credential store;
  a test MUST scan the files.
- **FR-008**: The rule part (variable classification, log line) MUST be Qt-free; the file hash may use the service layer.

### Key Entities

- **CliPreflight**: ok, failure, auth mode, offending variable names, CLI version text, binary SHA-256, log line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 11 named API-key variables (plus one ANTHROPIC_..._KEY pattern case) cause a refusal with no
  process started.
- **SC-002**: A clean environment passes and the cell record carries the auth mode (acceptance of the ledger entry).
- **SC-003**: 0 credential-location strings in the scanned source files; 0 variable values in any output.

## Assumptions

- The variable list follows Claude Code's documented environment variables; a new one found later becomes a new list
  version recorded in the cell record's auth mode text.
- The CLI version text comes from `claude --version` run once per lane by the lane driver (a no-send call); this feature
  only records it.

## Out of Scope

- Reading Claude Code's own settings or credential store (never, Q6); the lane driver's weekly-usage rule.
