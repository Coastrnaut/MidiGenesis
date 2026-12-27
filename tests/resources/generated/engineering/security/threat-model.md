# MidiGenesis threat model

Generated from `docs/architecture/threat-register.json` by `mg_repo_check threat-model --write`.
Do not edit by hand; CTest `governance.threat_model` fails when this file is stale.

Likelihood and impact use a three-level scale (low, medium, high) for prioritising only; they are
not a quantitative risk score. An entry's status is its weakest mitigation: it is `implemented` only
when every mitigation is implemented and cites a registered automated test.

## Trust boundaries

| Boundary | Trusted side | Untrusted input |
|---|---|---|
| User and project files | application | project JSON, MIDI, MusicXML/import files, prompts |
| Local model (LM Studio/Qwen) | application | model output over loopback HTTP |
| Remote provider (Claude API) | application | responses, redirects, endpoint configuration |
| Tool clients (MCP stdio) | tool server | tool requests and arguments |
| Extensions and workers | host | manifests, child-process output, crashes |
| Supply chain | repository | dependencies, model files, downloads |

## Summary

- Threats: 32; fully mitigated with tests: 32; open (planned work remains): 0.

- Spoofing (S): 2
- Tampering (T): 7
- Repudiation (R): 3
- Information disclosure (I): 7
- Denial of service (D): 6
- Elevation of privilege (E): 7

## Register

| ID | STRIDE | Area | Asset | Entry point | Threat | L | I | Status |
|---|---|---|---|---|---|---|---|---|
| T01 | T | prompts | composition plan | prompt text box / CLI --prompt | Prompt text injects instructions or oversized input that changes the plan outside the requested scope | high | medium | implemented |
| T02 | T | model-output | song state | local or remote model response | Malformed or hostile model output corrupts the song or bypasses track/note locks | high | high | implemented |
| T03 | E | model-output | host machine | model output naming a program, path or URL | Prompt injection makes the model request command execution or arbitrary file/network access | medium | high | implemented |
| T04 | E | tool-calls | workspace and files | MCP tool request arguments | A tool client passes paths or arguments that escape the workspace or invoke unintended operations | medium | high | implemented |
| T05 | D | tool-calls | tool server availability | MCP stdio requests | Flooding or malformed tool requests exhaust CPU or memory | medium | medium | implemented |
| T06 | T | tool-calls | song state | tool responses fed back to a model | A tool response carries injected instructions that a model then follows | medium | medium | implemented |
| T07 | S | provider-endpoints | prompts and project data | provider URL configuration | A spoofed or attacker-chosen endpoint receives requests | medium | high | implemented |
| T08 | I | provider-endpoints | prompts and project data | HTTP redirect from a provider | A redirect sends the request and credentials to another host | medium | high | implemented |
| T09 | I | provider-endpoints | user privacy | any outbound connection | Silent network use or remote fallback leaks data without consent | low | high | implemented |
| T10 | I | secrets-logs | API key | settings, project files, logs | The Claude API key is stored in plain text, written to a project or printed in logs | medium | high | implemented |
| T11 | R | secrets-logs | accountability for remote calls | provider session | Remote calls and their cost cannot be attributed or reviewed afterwards | medium | medium | implemented |
| T12 | D | provider-endpoints | user money and time | provider requests | Runaway requests spend money or hang the application | medium | high | implemented |
| T13 | T | filesystem | user projects | save/export while interrupted | A crash or interruption leaves a truncated project file | medium | medium | implemented |
| T14 | E | filesystem | files outside the library | export and library file names | Path traversal in names writes outside the chosen folder | low | high | implemented |
| T15 | E | extensions-workers | host machine | third-party extension executable | A hostile extension reads user files or uses the network | medium | high | implemented |
| T16 | S | extensions-workers | extension trust | extension manifest | An unvalidated or impersonating extension is loaded automatically | medium | medium | implemented |
| T17 | D | extensions-workers | studio responsiveness | worker process protocol | A crashing, hanging or garbage-emitting worker freezes or crashes the host | medium | medium | implemented |
| T18 | D | malformed-input | application stability | project JSON and project files | Malformed or hostile project files crash the parser or exhaust memory | medium | medium | implemented |
| T19 | D | malformed-input | application stability | imported Standard MIDI Files | Malformed MIDI crashes import or silently loses data | medium | medium | implemented |
| T20 | T | malformed-input | MGL documents | MGL text and patches from users or models | Hostile MGL input crashes the compiler or applies a partial patch | medium | medium | implemented |
| T21 | T | supply-chain | shipped product | third-party components and model files | Unlisted or incompatibly licensed components, or removed neural runtimes, re-enter the build | low | medium | implemented |
| T22 | E | supply-chain | core library boundary | build definitions | Network or Qt code leaks into the Qt-free core, widening the attack surface of every consumer | low | medium | implemented |
| T23 | T | supply-chain | build reproducibility | build definitions | The build silently fetches code from the network at configure time, or tracked files leak personal paths | low | medium | implemented |
| T24 | R | prompts | reproducibility of results | generation requests | A generated result cannot be traced to the request, seed and engine that produced it | low | low | implemented |
| T25 | I | secrets-logs | API keys of the owner's accounts | owner-managed plain-text key file (claude-api.txt, git-ignored) in the repository root | A plain-text key file is committed to git, or keys loaded from it leak into settings, logs, audit records, transcripts, exports or status texts | medium | high | implemented |
| T26 | I | secrets-logs | provider conversation text kept in a workspace project | optional workspace transcripts (MG-491/MG-492) | Transcript text is stored in plaintext, readable by another Windows account, kept without the person's choice, or deleted together with musical work | medium | high | implemented |
| T27 | I | filesystem | transcripts and credentials | portable archive, backup and project export | A shared archive, backup or export carries transcript text, transcript settings, keys or personal paths | medium | high | implemented |
| T28 | E | provider-endpoints | user consent and network use | reopening a workspace project or resuming a task | Reopening, resuming or switching provider sends requests automatically or grants consent on the person's behalf | medium | high | implemented |
| T29 | D | provider-endpoints | user money | provider requests across restarts and concurrent chains | Requests are charged twice after a crash or overspend a budget through concurrent chains | medium | high | implemented |
| T30 | E | tool-calls | song state and the main branch | in-app role tools offered to Claude or a local model | A model offered tools changes the song directly, writes the main branch or calls a tool that was not offered | medium | high | implemented |
| T31 | R | secrets-logs | accountability for provider exchanges in a project | workspace provider audit | Provider exchanges of a project cannot be traced to the result, or the audit holds prompt text or secrets | low | medium | implemented |
| T32 | I | prompts | unshared parts of the song and project metadata | context sent with a role request | A request carries more than it may: a song with private parts, metadata, or raw media | medium | medium | implemented |

## Mitigations

### T01: Prompt text injects instructions or oversized input that changes the plan outside the requested scope

- implemented: Prompt compiler maps text to a bounded typed request; unknown content cannot widen it (tests: `test_ai::promptCompiler`, `test_security::requestAndPlanFuzz`)
- implemented: MGL semantic validation of every model-authored MGL plan or patch before it reaches the score (tests: `backlog.r8_065.ac01`)

### T02: Malformed or hostile model output corrupts the song or bypasses track/note locks

- implemented: Plan and phrase JSON is schema-validated with bounded retries and lock enforcement (tests: `test_ai::planSchemaAndRetries`, `test_ai::phraseJsonValidationAndLocks`, `test_ai::criticValidated`)
- implemented: Strict structured outputs from the provider (MG-173): the plan schema is sent as the output format where supported and checked locally against the documented subset; every reply is bounded-parsed, schema-validated and then semantically validated, so a schema-valid but invalid plan is never used; bounded repair; refusal/truncation never repaired (tests: `test_structured::schemaValidSemanticallyInvalidPlansFail`, `test_structured::schemaValidatorTable`, `test_structured::providerSubsetRefusals`, `test_structured::unsupportedSchemaSendsNothing`, `test_structured::boundedParsing`, `test_structured::stopReasonsAreNotRepaired`, `test_structured_claude::requestCarriesOutputFormat`, `test_structured_claude::semanticallyInvalidPlanFailsOverTheWire`)

### T03: Prompt injection makes the model request command execution or arbitrary file/network access

- implemented: Surface policy forbids shells and unallowlisted process launches or transports in tool, orchestration, MGL, provider and AI code (tests: `governance.threat_model`, `governance.threat_model_negative`)
- implemented: Tool registry exposes only typed musical tools; no shell, file or network tool (closed capability set, forbidden name/capability tokens refused, bounded closed input schemas) (MG-183) (tests: `test_mcp_registry::noShellFileOrNetworkTools`, `test_mcp_registry::forbiddenCapabilitiesRefused`, `test_mcp_registry::registrationFixtureCases`, `core.mcp_standalone`)
- implemented: MG-196: credential, secret, password, token and web/network words are refused in tool names and capabilities as well; no grant can name a capability outside the closed set (tests: `test_mcp_permissions::noShellNetworkOrCredentialTools`)

### T04: A tool client passes paths or arguments that escape the workspace or invoke unintended operations

- implemented: MCP permissions (MG-196): every tool call runs only when all capabilities it declares are granted; defaults are read only; candidate.write and export.render only by the user at server start (--grant), project.mutate never from the command line; denial happens before argument validation and runs nothing; per-session restrictions narrow only; a bounded audit records every call without arguments or results (tests: `test_mcp_permissions::unauthorizedMutationDenied`, `test_mcp_permissions::grantsOpenExactlyTheirClass`, `test_mcp_permissions::sessionRestriction`, `test_mcp_permissions::auditHasNoArguments`, `test_mcp_permissions::defaultsAreReadOnly`, `mcp.stdio_bad_grant`, `mcp.stdio_grant_project_mutate`, `core.mcp_standalone`)
- implemented: Workspace-scoped sessions: roots fixed at launch, no path accepted or returned by any tool, opaque per-session ids, containment re-checked at open, candidates in memory via the transaction engine, no cross-session access (MG-185) (tests: `test_mcp_workspace::noAbsolutePathAccess`, `test_mcp_workspace::crossSessionIsolation`, `test_mcp_workspace::rootsValidated`, `mcp.stdio_bad_root`)
- implemented: Export tools (MG-195) never write files: exports are returned as bounded content (base64 or text, at most 180000 bytes, with SHA-256 and provenance written_to_disk false); no export tool accepts a path, folder, file name or destination (closed schemas); no file-writing API exists in src/mcp (source scan); export is off unless the user grants export.render when starting the server, checked before any rendering (tests: `test_mcp_export::noFileWritten`, `test_mcp_export::noFileWriteInSource`, `test_mcp_export::confirmationRequired`, `test_mcp_export::registryClassRules`, `mcp.export_musicxml_xsd`)

### T05: Flooding or malformed tool requests exhaust CPU or memory

- implemented: Stdio transport bounds each message to 1 MiB (oversized lines discarded without buffering), refuses batches and malformed JSON-RPC with typed errors and keeps serving (MG-184) (tests: `test_mcp_server::protocolErrors`, `mcp.stdio_noise`)
- implemented: MG-199: every registered tool is fuzzed with seeded schema-derived valid, boundary, invalid and adversarial argument sets through the full server path (no crash, typed error texts, results within 256 KiB, calls within budget); an adversarial JSON corpus and a timeout fixture pin outcomes; per-call argument bound (512 KiB), server-wide and per-session token buckets and per-session call totals refuse excess calls before validation with mcp.quota.* errors, run nothing, consume nothing and are audited as throttled (tests: `test_mcp_fuzz::everyToolSurvivesFuzzing`, `test_mcp_fuzz::adversarialFixture`, `test_mcp_fuzz::timeoutFixture`, `test_mcp_quotas::burstAndRefill`, `test_mcp_quotas::sessionTotal`, `test_mcp_quotas::serverBucketAcrossSessions`, `test_mcp_quotas::argumentsTooLarge`, `test_mcp_quotas::refusalsRunNothingAndAreAudited`, `core.mcp_standalone`)

### T06: A tool response carries injected instructions that a model then follows

- implemented: Strict tool-use validation of every tool call against its schema (MG-174): tools are sent with strict: true and checked locally against the documented subset and limits; a call to a tool that was not offered runs nothing of its turn and stops the loop; ids must be unique and answered exactly once; inputs are schema-validated before any handler runs; the loop is bounded (tests: `test_tool_loop::unknownToolIsRefused`, `test_tool_loop::invalidInputGetsErrorResultThenRecovers`, `test_tool_loop::tooManyInvalidInputsStop`, `test_tool_loop::correlationIdsAreChecked`, `test_tool_loop::loopIsBounded`, `test_tool_loop::definitionsAreValidatedLocally`, `test_tool_loop::requestValidationOfToolTurns`, `test_tool_use_claude::unknownToolOverTheWireRunsNothing`, `test_tool_use_claude::twoTurnExchangeOnTheWire`)
- implemented: MCP prompts (MG-197): user-supplied prompt arguments are validated (declared names, strings, bounded, no control characters) and inserted only inside one escaped <user_data> block each, after a fixed statement that the block is data; fixed prompt texts never grant permissions or apply changes; resources are served only from fixed versioned identifiers and opaque session/project ids (no file, path or URL) (tests: `test_mcp_resources::promptInjectionStaysInsideDataBlocks`, `test_mcp_resources::projectSummaryByOpaqueIds`, `test_mcp_resources::capabilitiesAnnouncedInBothEras`, `mcp.stdio_resources`)
- implemented: Transactional edit tools (MG-194): a model-proposed patch is applied all-or-nothing through the transaction engine on a copy and stored only as a temporary session candidate; any refusal (failing operation, locked material, stale base revision, full storage, malformed patch) leaves the session identical; stale revisions are refused; undo removes the newest candidate step after an expected-revision check; the user's project and file are never changed and applying a candidate stays a user action in the studio (tests: `test_mcp_edit::applyIsAtomic`, `test_mcp_edit::staleRevisionRefused`, `test_mcp_edit::undoChain`, `test_mcp_edit::previewMatchesApply`, `core.mcp_standalone`)

### T07: A spoofed or attacker-chosen endpoint receives requests

- implemented: Offline by default; remote hosts only from an explicit allowlist with https on 443, no userinfo, no private addresses (tests: `test_netpolicy::defaultsAreOffline`, `test_netpolicy::endpointTable`, `test_netpolicy::knownAnthropicEntryIsInactiveUntilAdded`)
- implemented: DNS resolution and SSRF checks on the resolved address before connecting; canonical IP literals only, no IPv4-mapped IPv6, IDN compared in punycode, private networks only through an exact approved local profile, TLS peer verification enforced (residual risk: the OS may resolve again at connect time; no IP pinning) (tests: `test_endpoint_policy::surprisesAreRefused`, `test_endpoint_policy::approvedLocalProfile`, `test_endpoint_policy::resolvedAddressesAreChecked`, `test_endpoint_policy::guardedTransportRefusesRebindingWithoutConnecting`, `test_endpoint_policy::tlsVerificationEnforced`, `test_endpoint_policy::noTlsBypassInSource`)
- implemented: MG-172: provider endpoint, model id and the optional anthropic-workspace-id are user-entered and validated (wrkspc_ format, no header injection); an invalid workspace id is refused before any connection; no built-in model id (tests: `test_provider_settings::workspaceIdValidation`, `test_provider_settings::invalidWorkspaceRefusedBeforeConnection`, `test_provider_settings::workspaceHeaderOnlyWhenConfigured`, `test_provider_settings::noHardcodedModelIdInProductSources`)

### T08: A redirect sends the request and credentials to another host

- implemented: Redirects are never followed by the LLM transport (tests: `test_llm_client::redirectsAreNotFollowed`)

### T09: Silent network use or remote fallback leaks data without consent

- implemented: Offline default makes zero connections; fallback is the offline engine, never a remote one (tests: `test_netpolicy::offlineDefaultMakesZeroConnections`, `test_llm_client::offlineDefaultNeverConnects`, `test_ai::hybridRouterFallsBackOffline`)
- implemented: Explicit per-provider consent before the first remote call: service-layer gate per destination, provider and model (session or persistent), disclosure dialog defaulting to Do not allow, consented limits, revocation cancels in-flight and queued work (tests: `test_consent::noRequestBeforeOptIn`, `test_consent::directProviderRequiresConsent`, `test_consent::revokeCancelsInFlightAndQueuedWork`, `test_consent::limitsAreEnforced`, `test_consent::consentIsPerDestinationAndModel`, `test_consent_dialog::showsEverythingAndDefaultsToDeny`, `test_consent_dialog::requestConsentRecordsOnlyAffirmativeChoice`)
- implemented: MG-172: studio provider workflows show the consent prompt before any job is created; denial creates no job and makes zero connections; a session grant is reused; provider settings default to Offline (tests: `test_provider_panel::consentDeniedSendsNothing`, `test_provider_panel::consentAllowedSendsAndIsReused`, `test_provider_panel::gateReasons`, `test_provider_settings::defaultsAreOffline`)
- implemented: Typed provider failures with visible, local-only fallback: a remote provider is refused as a fallback before anything is sent, a cancelled request is never rescued by a fallback, a fallback that answers is named in a notice together with the primary failure; only rate limits are retried automatically, with bounded deterministic backoff inside the budget loop; server errors, overload, timeouts and dropped connections are never resent automatically and are held for the person (tests: `test_resilience::remoteFallbackIsRefused`, `test_resilience::localFallbackIsVisible`, `test_resilience::cancelledPrimaryHasNoFallback`, `test_resilience::retriesAreBounded`, `test_resilience::uncertainOutcomesAreNeverResent`, `test_resilience::nonRetryableKindsAreNotRetried`, `test_resilience_http::remoteCompatibleFallbackIsRefusedBeforeAnyConnection`, `test_resilience_http::claudeFailureTable`, `test_resilience_http::compatibleFailureTable`)

### T10: The Claude API key is stored in plain text, written to a project or printed in logs

- implemented: Windows Credential Manager storage for keys (validated, wiped buffers, deletion); keys never in projects or settings files; provider failure text redacted (tests: `test_credentials::roundTripAndDeleteInCredentialManager`, `test_credentials::invalidKeyIsNeverStored`, `test_credentials::secretNeverPersistedInPlaintext`, `test_credentials::claudeFailureTextIsRedacted`, `test_claude_messages::keyNeverInFailureText`)
- implemented: MG-172: the Models panel key field writes only to Windows Credential Manager (masked, cleared after save); settings migration moves key-like values into the credential store and erases them from the settings file, never overwriting a stored key (tests: `test_provider_panel::apiKeyFieldUsesCredentialStoreOnly`, `test_provider_panel::apiKeyWindowsCredentialManagerRoundTrip`, `test_provider_panel::migrationRunsAtStartup`, `test_provider_settings::migrationMovesAndErasesSecrets`, `test_provider_settings::migrationNeverOverwritesStoredKey`)
- implemented: Redacted logs and minimised retained payloads: every provider request passes a redaction wrapper (paths, e-mails, key-like and listed secrets, user and computer names) with a minimal musical score context (no title, track names or metadata by default) and caps; a payload preview built by the same code shows exactly what is sent with credentials as [REDACTED]; retention disclosure per provider; local transcripts off by default, redacted, purged after the configured days and deletable; network client code only in the guarded transport (tests: `test_privacy::redactsPathsInManyForms`, `test_privacy::redactsEmailsSecretsAndPersonalTerms`, `test_privacy::minimalContextWithholdsTitleNamesAndMetadata`, `test_privacy::filteredProviderSendsOnlyRedactedText`, `test_privacy_payload::noSeededStringReachesTheServer`, `test_privacy_payload::claudePreviewEqualsSentBody`, `test_privacy_payload::transcriptRetentionOffByDefault`, `test_privacy_payload::transcriptPurgeAndDelete`, `test_privacy_payload::noTelemetrySurface`, `core.provider_ops`)

### T11: Remote calls and their cost cannot be attributed or reviewed afterwards

- implemented: Session audit log with replay: one record per provider exchange (provider, model, mock flag, request schema hash, tool names, request/response hashes, usage, stop reason, failure, redacted request id) plus the accepted score hash; optional redacted transcript, plain with an integrity hash or encrypted for the current Windows user; offline replay reproduces the accepted score and stops on divergence; retention and deletion (tests: `test_audit::recordsEveryExchange`, `test_audit::hashesMatchOracle`, `test_audit::noTextWithoutTranscript`, `test_audit::replayFailuresAreTyped`, `test_audit_replay::replayReproducesAcceptedScore`, `test_audit_replay::divergentReplayStops`, `test_audit_replay::encryptedFileIsUnreadableAndRoundTrips`, `test_audit_replay::plainFileHoldsNoSecretsAndDetectsTampering`, `test_audit_replay::storeRetentionAndDeletion`, `core.provider_ops`)

### T12: Runaway requests spend money or hang the application

- implemented: Request timeouts and cancellation in the LLM client (tests: `test_llm_client::timeoutAndCancellation`)
- implemented: MG-175: streamed responses are bounded (line, event, text, tool input, total size), end on an idle timeout or cancellation (including a cancelled studio job) within the poll interval, and are used only after message_stop; partial output is never returned or committed to the score (tests: `test_streaming_claude::idleTimeoutDiscardsPartialOutput`, `test_streaming_claude::cancellationMidStream`, `test_streaming_claude::providerCancelWhileStalled`, `test_streaming_claude::earlyCloseIsIncomplete`, `test_streaming_studio::cancelledStreamDoesNotTouchTheScore`, `test_streaming_studio::stalledStreamTimesOutWithoutCommit`, `test_stream::boundsAreEnforced`, `test_stream::incompleteStreamHasNoResult`)
- implemented: Token, cost and rate budgets: worst-case preflight before every attempt (requests, input/output/total tokens, user-priced cost, session time, pace) failing closed without explicit per-attempt approval; ledger of every attempt with unknown prices labeled; bounded, budget-checked 429 retries that honour retry-after, x-should-retry and spend limits; cancellable waits (tests: `test_budget::requestLimitFailsClosed`, `test_budget::worstCaseOutputIsCheckedBeforeSending`, `test_budget::approvalCoversOneAttempt`, `test_budget::costLimitWithUnknownPriceNeedsApproval`, `test_budget::unknownPriceIsLabeledNeverZero`, `test_budget::retryNeedsBudget`, `test_budget_http::alwaysRateLimitedIsBoundedAndVisible`, `test_budget_http::spendLimitIsNotRetried`, `test_budget_http::shouldRetryFalseIsNotRetried`, `test_budget_http::cancelDuringRetryWait`, `test_streaming_claude::budgetChargesFinalCumulativeUsage`, `test_streaming_claude::budgetChargesWorstCaseForUnfinishedStream`, `core.provider_ops`)

### T13: A crash or interruption leaves a truncated project file

- implemented: Atomic saves keep the last valid file; journal recovery (tests: `test_project::interruptionPreservesLastValidFile`, `test_project::journalRecoversLastCompleteSnapshot`, `test_export::bundleAtomicWithManifestAndReferenceArtifacts`)

### T14: Path traversal in names writes outside the chosen folder

- implemented: Batch export and library reject traversal names (tests: `test_playback_library::batchExportCancelRecoverAndTraversal`)

### T15: A hostile extension reads user files or uses the network

- implemented: AppContainer + Job Object sandbox denies network, loopback and user files and enforces limits (tests: `test_sandbox::networkAndLoopbackDenied`, `test_sandbox::userFilesDenied`, `test_sandbox::resourceLimitsEnforced`)

### T16: An unvalidated or impersonating extension is loaded automatically

- implemented: Manifest validation and explicit user enablement; missing executables refused (tests: `test_extensions::discoveryValidationAndExplicitEnable`, `test_sandbox::missingExecutableRefused`)

### T17: A crashing, hanging or garbage-emitting worker freezes or crashes the host

- implemented: Worker protocol handshake, version check, timeouts, crash and bad-JSON handling, cancellation (tests: `test_worker_host::protocolMismatchRefused`, `test_worker_host::crashTimeoutBadJson`, `test_worker_host::cancellation`)

### T18: Malformed or hostile project files crash the parser or exhaust memory

- implemented: Seeded parser fuzzing and resource limits; corrupted files refused (tests: `test_security::projectJsonFuzz`, `test_security::projectFileFuzz`, `test_security::resourceLimits`, `test_project::corruptedOrTruncatedRefused`)

### T19: Malformed MIDI crashes import or silently loses data

- implemented: Malformed-fixture and seeded fuzz tests; import warnings instead of silent loss (tests: `test_midi::malformedFixtures`, `test_midi::seededFuzzNeverCrashes`, `test_midi::importWarningsNoSilentLoss`)

### T20: Hostile MGL input crashes the compiler or applies a partial patch

- implemented: Transactional MGL patches (tests: `test_mgl_transaction::atomicityAtEveryPosition`, `test_mgl_transaction::randomTransactionsProperty`, `test_mgl_patch::randomPatchProperty`)
- implemented: MGL robustness fuzzing (tests: `test_mgl_robustness::adversarialCasesFailBounded`, `test_mgl_robustness::textAndJsonFuzzCampaign`, `cli.r6_mgl_fuzz_modes`)

### T21: Unlisted or incompatibly licensed components, or removed neural runtimes, re-enter the build

- implemented: SBOM and distribution checks reject unlisted components and model files in the package (tests: `governance.sbom`, `governance.distribution`)

### T22: Network or Qt code leaks into the Qt-free core, widening the attack surface of every consumer

- implemented: Architecture include/link rules and the Qt-free core build (tests: `governance.architecture`, `governance.architecture_negative`, `core.standalone`)

### T23: The build silently fetches code from the network at configure time, or tracked files leak personal paths

- implemented: Repository hygiene test forbids FetchContent/ExternalProject/file(DOWNLOAD) and personal absolute paths (tests: `policy.repo_hygiene`)

### T24: A generated result cannot be traced to the request, seed and engine that produced it

- implemented: Reproducibility manifest re-generates identical output (tests: `test_export::reproducibilityManifestReproduces`, `cli.reproduce`)

### T25: A plain-text key file is committed to git, or keys loaded from it leak into settings, logs, audit records, transcripts, exports or status texts

- implemented: Owner opt-in (MG-169/MG-172 amendment): the key file is read only when its path is set in the Models panel (empty by default); only the path and the selected e-mail are persisted, never a key; keys are shown masked and parser issues report line numbers without key text (tests: `test_key_accounts::malformedBlocksAreReportedByLineWithoutKeyText`, `test_key_accounts::maskingShowsOnlyTheLastFour`, `test_key_file::settingsPersistPathAndEmailOnly`, `test_key_file_panel::startupLoadsTheFileAndSelectsTheFirstAccount`, `test_key_file_panel::switchAccountPersistsTheEmailOnly`)
- implemented: Git-ignore (claude-api.txt, *.keys.txt, *-api-keys.txt) enforced by the repository hygiene test, which fails when a key file is tracked or a tracked file contains a real-looking Anthropic key not marked fake; a negative control proves both failure modes (tests: `policy.repo_hygiene`, `policy.secret_scan_negative`)
- implemented: Never logged: every loaded key is registered as a session secret and masked by redactSecrets and the MG-179 redactText whatever its prefix; failover and limit notices name e-mails only and never enter composition metadata (tests: `test_key_accounts::loadedKeysAreRedacted`, `test_key_file::redactSecretsMasksLoadedKeys`, `test_key_file_panel::studioFailsOverOnRejectedKey`, `core.key_accounts`)
- implemented: No key switching on usage limits: only 401/403 move to the next account with a visible notice; 429, spend limits and 529 stop on the same account; all accounts rejected stops without a silent fallback to another key source (tests: `test_key_file::failoverOn401And403OverHttp`, `test_key_file::noFailoverOnRateLimitSpendLimitOrOverload`, `test_key_file::rateLimitRetriesStayOnTheSameAccount`, `test_key_file::credentialSourcePrecedence`, `test_key_file_panel::studioDoesNotSwitchOnRateLimit`)

### T26: Transcript text is stored in plaintext, readable by another Windows account, kept without the person's choice, or deleted together with musical work

- implemented: Transcripts are off by default; text is accepted only already redacted (re-redaction must change nothing) and only as ciphertext from a cipher bound to the current Windows user; without a working cipher nothing is stored (tests: `test_transcript_dpapi::failingCipherStoresNothing`, `test_transcript_dpapi::dpapiRoundTripAndForeignContexts`, `core.transcript_vault_standalone`)
- implemented: Listing never decrypts; delete one, all or expired asks first and never touches versions, candidates, history or audit rows (tests: `test_transcript_controls::listAndDeleteWithoutDecrypting`, `test_transcript_controls::deletionKeepsSongCandidateHistoryAndAudit`, `test_transcript_controls::defaultsApplyAndAccessibility`)

### T27: A shared archive, backup or export carries transcript text, transcript settings, keys or personal paths

- implemented: Archives and backups scrub the export-excluded transcript tables unless the person chooses otherwise; a protected archive keeps ciphertext only; archives hold no secrets or paths (tests: `test_workspace_portable_transcripts::defaultArchiveCarriesNoTranscript`, `test_workspace_portable_transcripts::protectedArchiveKeepsCiphertextOnly`, `test_transcript_controls::exportExclusionRule`, `test_workspace_backup::readOnlyOpenerAndTranscriptOptIn`, `test_workspace_archive::noSecretsOrPaths`)

### T28: Reopening, resuming or switching provider sends requests automatically or grants consent on the person's behalf

- implemented: Reopen and recovery send nothing; a resumed tool loop replays saved answers; only the consent dialog grants consent; switching provider needs a successful consent check (tests: `test_consent_gate::resumeNeverReauthorizes`, `test_consent_gate::revocationIsFinalEvenAfterRegrant`, `test_resume_routing_sqlite::toolLoopResumesAfterReopenAtEveryPoint`, `core.resume_routing_standalone`)

### T29: Requests are charged twice after a crash or overspend a budget through concurrent chains

- implemented: Every attempt reserves its worst case in the workspace ledger before sending; interrupted attempts stay charged as uncertain; an unknown outcome is re-sent only after the person acknowledges a possible duplicate charge (tests: `test_provider_budget_sqlite::twoHandlesCannotOverspend`, `test_provider_budget_sqlite::interruptedAttemptsRecoverAsUncertain`, `test_resume_routing_sqlite::linkedChargeSurvivesReopen`, `core.resume_routing_standalone`)

### T30: A model offered tools changes the song directly, writes the main branch or calls a tool that was not offered

- implemented: Each role gets a curated read/analyze/propose set (at most 20 strict tools); propose only stores a candidate on a draft branch; tools not offered never run; a changed main head stops the run (tests: `test_mcp_role_tools::toolLoopStagesProposalOnly`, `test_mcp_role_tools::notOfferedToolNeverRuns`, `test_mcp_role_tools::mainChangedGuardStopsTheRun`, `test_mcp_role_tools::allRoleSetsValidate`)
- implemented: The workspace service refuses agent commits to main, approvals and lock changes by agents (tests: `core.workspace_service_standalone`, `core.mcp_song_workspace_standalone`)

### T31: Provider exchanges of a project cannot be traced to the result, or the audit holds prompt text or secrets

- implemented: Append-only, hash-only audit rows per exchange linked to the exact stored result; no prompt, answer, key, e-mail or path (tests: `test_provider_audit_sqlite::auditSurvivesRestartAndLinksExactResult`, `test_provider_audit_sqlite::candidateLink`, `core.provider_audit_standalone`)

### T32: A request carries more than it may: a song with private parts, metadata, or raw media

- implemented: A song with any private mark is refused on every AI route: each request states which song it holds, the shared provider chain compares it with the marks that hold directly before the send, and a request without a statement is refused (MG-4303, MG-4338, MG-4339) (tests: `test_private_gate::unknown`, `test_private_gate::saved`, `test_private_gate::running`, `test_private_gate::retry`, `test_private_routes::r1_ask`, `test_private_routes::r1_edit`, `test_private_routes::r2_cli`, `test_private_routes::r4_compose`, `test_private_routes::r5_generate`, `test_private_routes::r6_region`, `test_private_routes::r7_window`)
- implemented: Raw media is refused before sending. The scoped context of the library carries only the selection; no window or command uses it yet (tests: `test_context_minimization::onlySelectionShared`, `test_context_minimization::metadataTitleAndNamesNeverByDefault`, `test_context_minimization::privacyLayerRefusesRawMedia`, `test_context_chain::rawMediaRefusedBeforeTheAdapter`)

## Open risks

- none

## Tool-surface allowlist

Command shells are never allowed. These process launches and transports are the only ones permitted
in scanned code (`src/mgl`, `src/orchestration`, `src/mcp`, `src/qt`, `src/ai`, `include/midigenesis/mgl`, `include/midigenesis/orchestration`, `include/midigenesis/mcp`, `include/midigenesis/qt`, `include/midigenesis/ai`):

| File | Call | Justification |
|---|---|---|
| `src/qt/sandbox.cpp` | `CreateProcess` | launches a manifest-approved local extension executable suspended inside an AppContainer and Job Object with no network capability (test_sandbox) |
| `src/qt/worker.cpp` | `QProcess` | starts the sandboxed local worker host from a validated manifest path; program is never taken from prompts, model output or tool arguments (test_worker_host) |
| `include/midigenesis/qt/worker.h` | `QProcess` | declaration of the worker host process member used by src/qt/worker.cpp |
| `src/qt/claude_cli.cpp` | `QProcess` | MG-1206/1209 Claude Code CLI experiment backend: starts only the configured claude program (never a shell, never taken from prompts, model output or tool arguments) with a fixed argument list (no --bare, tools off, isolation flags) and an allow-listed environment, after the auth preflight refuses API-key variables, in a temporary cell folder outside any repository; kills only its own child on limits or cancel; reachable only through the provider factory experiment_cli entry (test_claude_cli_invoker, test_claude_cli_preflight, test_claude_cli_provider) |
| `src/qt/cli_studio_route.cpp` | `QProcess` | MG-3588 studio Claude Code route: only asks the program the person chose or found (never a shell, never taken from prompts, model output or tool arguments) for `--version`, with no prompt and nothing sent, when the person presses Find Claude Code; every send goes through the invoker in src/qt/claude_cli.cpp under the studio_claude_cli entry (test_claude_cli_studio_route, test_cli_send_preview) |
| `src/qt/llm.cpp` | `QNetworkAccessManager` | the single guarded LLM transport; every request is evaluated by the MG-139 network policy first and redirects are refused (test_netpolicy, test_llm_client) |
| `src/qt/llm.cpp` | `QSocket` | MG-170: QSslSocket is referenced only for its peer-verification enum in providerTlsConfiguration() of the same guarded transport (verify peer, TLS 1.2+; test_endpoint_policy::tlsVerificationEnforced, test_endpoint_policy::noTlsBypassInSource). MAC-TEST-038: one QTcpSocket, opened only by plainHttpGet() inside guardedPostJson() after the same network policy and resolved-address checks, for a plain-http GET (local model listing and detection; remote http is refused by the policy) so the GET makes one connection attempt and is never resent (no proxy, no retry; test_local_compatible::refusedGetMakesOneAttempt) |
| `src/qt/stop_key_child.h` | `QProcess` | MG-4848: starts nothing; it only sets, before a start in src/qt/claude_cli.cpp or src/qt/cli_studio_route.cpp, that the program gets a process group of its own, so Ctrl+C in the console does not reach it (cli.factory_stop_key) |
| `src/qt/stop_key_child.h` | `CreateProcess` | MG-4848: the same helper only adds CREATE_NEW_PROCESS_GROUP through QProcess::CreateProcessArguments; it changes no program, argument or environment |
| `src/qt/self_detach.cpp` | `QProcess` | MG-3669 factory run --detach in midigenesis_ws: starts only this program's own executable (QCoreApplication::applicationFilePath) with the person's own factory arguments minus --detach; no shell, no other program; output goes to the run folder's runner.log (cli.factory_cli_route) |
| `src/qt/self_detach.cpp` | `CreateProcess` | MG-3669: the same detached start only sets CREATE_NO_WINDOW through QProcess::CreateProcessArguments so the background runner opens no console window; it changes no program, argument or environment |
