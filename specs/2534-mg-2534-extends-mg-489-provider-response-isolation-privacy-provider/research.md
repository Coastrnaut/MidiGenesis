# Research: MG-2534

## R1. Is the redirect refusal really one transport?

- Decision: yes, by design: every HTTP adapter calls `guardedPostJson` (src/qt/llm.cpp), which sets
  `ManualRedirectPolicy` (llm.cpp:344) and judges both its QNetworkAccessManager path and its plain-HTTP GET path with
  `judgeRedirect` (llm.cpp:340, 426). The residual is proof per route, not a second transport. The only other
  network seam is `ClaudeConnectConfig::transport`, a test-only injection (claude_connect_service.h:44-45).
- Rationale: one shared transport is the strongest guarantee; the test shows each adapter reaches it.
- Alternatives: per-adapter redirect code (rejected: duplicates the policy).

## R2. Second unoffered-tool layer

- Decision: assert the existing dispatch refusals directly: `runToolLoop` refuses unoffered names with `tool.unknown`
  (toolloop.cpp:150) and `ingestToolRun` with `ingest.tool_call`; the test drives them with an unwrapped scripted mock
  (no factory chain), so layer one is bypassed by construction.
- Alternatives: a test-only switch to disable isolation (rejected: MG-489 FR-009 forbids disabling it).

## R3. Role policy point

- Decision: `RoleProfile::proposesChanges` (role.h:29) is the existing source of truth. Check in ingestion and in the
  propose song tool, not only in tool-set building (role_tools), so a wrong tool set is still refused.
- Unknown role ids return the old route (tests use free role names such as "tester").

## R4. Fingerprint content

- Decision: head revision id, sorted branch names with heads, per track the sorted (stable id, pitch, start, duration,
  velocity, locked), track/chord/section locked flags and region locks, serialized as canonical JSON bytes.
- Alternatives: the stored project blob hash (rejected: does not show which part changed when a test fails).

## R5. No partial apply

- Decision: ingestion already builds a whole `NotePatch` and quarantines on the first issue before `checkNotePatch`
  (result_ingestion.cpp:710-713); nothing is stored until the candidate store. The test plants a mismatch at entry 31
  of 40 and checks the fingerprint plus that no candidate branch exists. A max-tokens stop is already quarantined as
  `ingest.provider` (result_ingestion.cpp:727-730).

## R6. Correction offer

- Decision: a new small unit over `IngestResult`; lines from `formatIngestIssueLines` (fixed text, capped at
  `kIssueLineLimit` = 20). "Ask again" yields request text for the ordinary consented path; MG-456 correction is not
  used because a quarantined result has no stored candidate.

## R7. Repair bound

- Decision: `StructuredOptions::maxAttempts` (structured.h:53, default 2, clamped 1..4) is the bound; isolation denials
  are non-retryable MalformedResponse failures (MG-489 FR-008), and the header says refusals and provider failures are
  never repaired (structured.h:7). The test counts sends on the scripted mock.
