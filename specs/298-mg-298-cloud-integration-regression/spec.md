# Feature Specification: MG-298 Cloud integration regression

**Feature Branch**: `worktree-agent-a98a17ee1b7404d0d` (spec directory `298-mg-298-cloud-integration-regression`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-298 Cloud integration regression: Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting across the provider stack (Claude adapter MG-168, network policy MG-170, consent MG-171, budget MG-176, privacy MG-179, audit MG-180, key-file loader with failover only on 401/403 and a manual switch on 429/spend/529 - never automatic switching on rate limits, local LM Studio provider MG-178, MCP tool registry). Built with mocks and loopback fake servers only; no real network. Acceptance: Mock and actual authorized provider smoke distinguished - a Qt-free classifier classifies each evidence record as mock or real (referencing MG-181 real smoke and MG-128 real Qwen runs, never calling a provider) and refuses a mock labelled real. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No real provider is contacted; the real
side is the existing owner-authorized evidence of MG-128 and MG-181.

- Q: What decides that an evidence record is "real" rather than "mock"? → A: All of: a 40-hex source revision, a UTC timestamp, status `completed`, at least one send with `ok: true` and `usage_reported: true` and a non-empty response model (remote sends also need a non-empty provider request id; the local compatible server of MG-128 does not record one), no mock marker anywhere (provider kind/name `mock`, `replay:` prefix, `is_mock`/`mock` true, or `mock`/`fake`/`stub`/`scripted` in provider, model, response model or request id), and an endpoint that is either HTTPS on a known provider host with `network_mode: remote` (real remote) or loopback with `network_mode: local`, a compatible (non-Claude) provider and every successful send's response model equal to the configured model (real local). A Claude provider on a loopback endpoint, a `harness` field naming a fake server, or a `key_material_scan` other than `clean` are mock markers / structural failures respectively. Anything failing a structural rule is `invalid`; a mock marker makes it `mock` (mock wins over invalid).
- Q: Where does the "declared" kind come from, given the historical evidence does not label itself? → A: From a committed smoke manifest (`tests/fixtures/cloud_regression/smoke_manifest.json`) listing each evidence path, an optional arm selector (`claude`, `local`, `runs[*]` …), its declared kind and whether it is required. A record may also self-declare via a top-level `smoke_kind`; when both exist they must agree.
- Q: How is a multi-arm record (MG-181: `claude` and `local` arms; MG-128: `runs[]`) classified? → A: Per arm. Shared fields (revision, timestamp) come from the top level; endpoint, network mode, model, status and sends from the arm (falling back to the top level). MG-128 has endpoint/model at the top level and sends in each run.
- Q: What does the regression suite treat as a "case through the composed stack" and where does it live? → A: A Qt test (`test_cloud_regression`) building the studio chain over the real Claude adapter and the real compatible adapter, pointed at `MockHttpServer` on 127.0.0.1; one test slot per scope area plus MCP and local-provider slots. Remote-mode TLS/allowlist checks use the pure policy and the guarded transport refusal (nothing connects). The suite also writes one mock evidence record into the build tree which the classifier must classify as mock.
- Q: How are fake accounts and keys written without real identities? → A: Keys contain `FAKE`; account labels are built at run time from a prefix, the `@` character and the reserved `.invalid` domain so no address literal appears in sources or fixtures.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One regression suite over the whole provider stack (Priority: P1)

The owner wants one suite that exercises the composed provider chain the studio actually uses (privacy filter,
audit recording, consent gate, budget, account failover, Claude adapter or local compatible adapter, guarded
transport) end to end against fake servers on this computer only, so a change in any one layer that weakens
credentials, consent, transport security, redirects, tool safety, cancellation, rate-limit handling or budget
accounting fails a single named test.

**Why this priority**: The individual features (MG-168..MG-180, the key-file amendment, MG-178, MCP) each have
their own tests; nothing yet proves they still hold together when stacked. This is the regression the acceptance
names.

**Independent Test**: run the suite with networking unplugged; every case passes, and the fake servers record
exactly which requests reached them.

**Acceptance Scenarios**:

1. **Given** no credential (empty key-file pool and empty credential store), **When** a request is sent through the stack, **Then** it fails as credential missing and the fake server receives nothing.
2. **Given** a key-file pool of three fake accounts, **When** the server answers 401 then 403 then success, **Then** the stack moves to the next account automatically each time, the notices name the accounts (never key text), and the ledger attributes each attempt to its account.
3. **Given** the active account receives 429, a spend-limit error or 529, **Then** the account never changes automatically, a "limit reached" notice names the account and retry time, and a later manual selection of another account is used by the next request.
4. **Given** consent was never granted or was revoked, **When** a remote-capable provider is called, **Then** it fails with consent required and nothing reaches the server; after a grant the same request is sent.
5. **Given** a plain `http://` endpoint on a public or private host, or an `https://` endpoint not on the allowlist, **Then** the transport refuses before connecting; only loopback may use plain HTTP.
6. **Given** the server answers with a redirect to another host, **Then** the redirect is not followed and the request fails as a policy/network failure; no second host is contacted.
7. **Given** the model asks to call a tool that was not offered, or offers schema-invalid input, or the tool result text contains instructions, **Then** the unknown call is refused without running any handler, invalid input is answered as an error, and injected text never changes the offered tool set or the request's model, endpoint or limits.
8. **Given** a request in flight against a server that never answers, **When** the user cancels, **Then** the call returns cancelled promptly and the budget records the attempt as sent with no reported usage, charged at its worst case (the request's maximum output) and with unknown cost, never as zero tokens.
9. **Given** a rate limit with a retry-after header, **Then** retries stay on the same account, are bounded, each retry is a budget-checked recorded attempt, and a retry-after beyond the wait cap is not waited for.
10. **Given** reported usage on every response, **Then** the ledger totals equal the sum of the reported input and output tokens, unknown prices are reported as unknown (never zero), and a request whose worst case exceeds a cap is refused before sending unless explicitly approved.
11. **Given** a key that appears in a request, an audit record or a failure message, **Then** it is redacted; no fixture key text appears in any recorded audit, notice or ledger summary.
12. **Given** the local compatible provider (LM Studio shape) on loopback, **Then** it needs no consent, is never treated as remote, and a fallback from it to a remote provider is refused (no silent remote fallback).
13. **Given** the MCP tool registry, **When** a tool call without the required grant or with an unknown name arrives, **Then** it is refused with a typed error and no project state changes.

---

### User Story 2 - Mock and actual authorized provider smoke distinguished (Priority: P1)

A reviewer reading evidence wants to know, for every provider evidence record, whether it came from a real,
owner-authorized model run or from a mock/fake, and wants any record that claims to be real but carries mock
markers to be refused.

**Why this priority**: This is the feature's acceptance. Mocks never count as real models (constitution).

**Independent Test**: run the classifier over the committed real evidence (MG-128 real Qwen runs; MG-181 real
smoke when present) and over synthetic fixtures; real records classify as real, mock fixtures as mock, and a mock
fixture labelled real is refused with a typed error.

**Acceptance Scenarios**:

1. **Given** each MG-128 `real-run/*/evidence.json`, **Then** it classifies as real, provider kind local, with a named reason list.
2. **Given** the MG-181 `real-smoke/*/evidence.json` (when merged), **Then** its Claude arm classifies as real remote and its local arm as real local.
3. **Given** evidence produced by the regression suite against fake servers, **Then** it classifies as mock.
4. **Given** a record that declares itself real but has a mock marker (mock provider, fake/mock/stub model or request id, missing revision, no reported usage, no successful exchange), **Then** the check refuses it with code `smoke.mock_labelled_real` and names the marker.
5. **Given** a manifest listing evidence paths and their declared kinds, **Then** the check reports one line per record (path, declared, classified, reasons) and fails if any mock is labelled real or a required record is missing.

---

### User Story 3 - Historical gates preserved (Priority: P2)

Existing provider tests, fixtures and real evidence stay unchanged; the suite only adds tests and a classifier.

**Independent Test**: the existing provider and core tests pass unchanged; no historical evidence file is modified.

**Acceptance Scenarios**:

1. **Given** the MG-128 and MG-181 evidence directories, **When** MG-298 is built and tested, **Then** no file in them is modified.
2. **Given** the core-only build, **Then** the classifier and its check build and pass without Qt.

### Edge Cases

- Evidence JSON that is not an object, unreadable, or larger than the bound: classified `invalid`, never real.
- A record with a real-looking shape but `isMock`/`mock: true`, provider `mock`, or a `replay:` provider: mock.
- A loopback endpoint with a real model listing and approvals is real local; a loopback endpoint whose model or request ids say mock/fake is mock. Loopback alone never decides.
- A record labelled mock that classifies real: reported as a mismatch (warning), not refused, since under-claiming is safe.
- MG-181 evidence absent on this branch (lead merges it separately): reported `absent (optional)`, not a failure; MG-128 evidence is required.
- Spend limit (a 429 without retry-after, per the provider's error documentation) and 529 overloaded: both are usage limits, never failover.
- Cancellation before any byte is sent versus during the wait for an answer: both return cancelled; neither switches account.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST compose the real decorators in the order privacy, recording, consent, account failover, budget, adapter (budget inside failover so rate-limit retries stay on one account, as in the key-file tests) and run every case against fake servers bound to the loopback interface; no case may contact any other host.
- **FR-002**: Credentials: missing credential fails before sending; 401/403 fail over to the next usable account automatically with a notice naming both accounts; exhaustion sends nothing further; keys never appear in notices, ledger summaries, failures or audit records.
- **FR-003**: Rate and spend limits (429, spend limit, 529): never switch accounts automatically; produce a limit-reached notice; a manual selection applies to the next request.
- **FR-004**: Consent: providers that require consent send nothing without a grant; revocation stops further sends; loopback local providers need none.
- **FR-005**: TLS/transport: plain HTTP is admitted only for loopback; non-allowlisted HTTPS hosts, user-info URLs and offline mode are refused before connecting; the HTTPS configuration verifies peers with TLS 1.2 or later.
- **FR-006**: Redirects are never followed; a 3xx answer is a failure and no other host is contacted.
- **FR-007**: Tool injection: unknown tools are refused with no handler run; invalid inputs are answered as errors within a bound; tool result text cannot alter the offered tools, model, endpoint or limits of subsequent requests.
- **FR-008**: Cancellation returns a cancelled failure within a bounded time; an attempt cancelled after sending is recorded as sent without reported usage and charged at its worst case (never as zero tokens).
- **FR-009**: Budget accounting: totals equal reported usage; unknown prices are unknown; caps refuse before sending unless an explicit approver allows; bounded rate-limit retries are each recorded.
- **FR-010**: Audit: every exchange of the stack is recorded with provider identity and the mock flag; recorded failures carry their code.
- **FR-011**: MCP: unknown tools and calls without the needed grant are refused with typed errors.
- **FR-012**: A Qt-free classifier MUST classify a provider evidence record (or each arm of a multi-arm record) as `real`, `mock` or `invalid` with a list of reasons, using only the record's contents (no network, no provider call).
- **FR-013**: The check MUST refuse a record declared real that classifies mock or invalid (code `smoke.mock_labelled_real` / `smoke.invalid_labelled_real`), report under-claims as warnings, and fail when a required record is missing.
- **FR-014**: A committed manifest MUST list the real evidence records (MG-128 required, MG-181 optional until merged) and synthetic mock fixtures with their declared kinds; the check runs in every preset including the core-only one.
- **FR-015**: No existing fixture, test or evidence file is modified; logs for this feature go under `.autonomy/evidence/MG-298/`.

### Key Entities

- **Smoke evidence record**: one provider run's evidence (endpoint, network mode, provider, model, revision, timestamp, sends with request ids, usage and status).
- **Classification**: kind (real / mock / invalid), provider class (remote / local / unknown), reasons, markers found.
- **Smoke manifest**: list of (path, arm selector, declared kind, required) entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All eight scope areas (credentials, consent, TLS, redirects, tool injection, cancellation, rate limits, budget accounting) have at least one passing case through the composed stack; 100% of cases pass with networking unavailable.
- **SC-002**: 0 requests reach any non-loopback address during the suite.
- **SC-003**: Every committed real evidence record (MG-128: 2 records) classifies real; every mock fixture classifies mock; 100% of mock-labelled-real fixtures are refused.
- **SC-004**: Cancellation of a hung request returns within 2 seconds.
- **SC-005**: Existing provider tests and historical evidence are unchanged (0 modified files under MG-128/MG-181 evidence).

## Assumptions

- Real provider runs are not repeated: MG-181 (Claude and local Qwen) and MG-128 (local Qwen) already recorded owner-authorized real evidence; this feature only reads it.
- "Actual authorized provider smoke" means evidence with a source revision, timestamp, successful exchanges with provider request ids and reported usage, a non-mock provider and model, and (for remote) an HTTPS endpoint of a known provider.
- Fake keys are clearly marked fake; account labels are generated at run time; no real key file is read.
- The MG-181 evidence may not yet be on this branch; the manifest marks it optional.
