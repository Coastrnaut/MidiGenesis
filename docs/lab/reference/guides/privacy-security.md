# Privacy and security guide (MG-576)

> The public guide [docs/guides/privacy-security.md](../../../guides/privacy-security.md) is the maintained one. This longer lab copy is kept for its
> detail and sources; where the two differ, follow the public guide.

This guide covers what happens to your music and your words when you use a model provider, what MidiGenesis keeps,
what a project archive contains, and how API keys are handled. It describes behaviour that exists and is tested on
main; each statement is listed with its source and test under "Source facts". The full threat model is
[docs/lab/engineering/security/threat-model.md](../../engineering/security/threat-model.md) (MG-144), and the older reference page is
[docs/lab/engineering/security/security.md](../../engineering/security/security.md).

MidiGenesis does not promise how long anyone keeps anything. It tells you what it stores itself, what it deletes when
you ask, and where copies can remain. What a provider keeps is the provider's own statement, quoted with sources in the
[provider privacy notice](provider-privacy-notice.md).

## Provider data flow

### AI offered first, nothing sent before you accept (MG-585)

Since the owner amendment of 2026-12-01 the studio offers AI generation first and falls back to offline; it is no
longer offline-only until you dig out a setting. The safeguards that stay:

- **Nothing before you accept.** The studio opens no outbound connection before you accept the AI offer in this
  session for a named provider. A stored earlier "yes" (per-user setting `ai/onlineOffer/choice`, values `undecided`,
  `ai`, `offline`, holding no provider name, key or prompt text) only preselects AI; reopening the studio never
  contacts a provider by itself.
- **Cloud consent recorded.** Claude and servers on other computers still need your recorded consent for that
  destination and model (step 5 below) in addition to accepting the offer.
- **The offline fallback is always announced.** Declining, a failed connection, a refused request, revoked consent or
  a refused provider switch moves the studio to offline composing with a message that names the reason and how to
  use AI again; it never goes offline silently.
- **No automatic provider switch.** The studio never moves your work from one provider to another on its own (remote
  or local); only you switch, with the new provider's consent.
- **No automatic resend of uncertain requests.** A request whose outcome is unknown is never sent again by itself.
  Automatic resend happens only after a rate limit (HTTP 429 that is not a spend limit), which the provider refuses
  before processing. Server errors (500/502/503), timeouts (408, 504, client timeouts), connections dropped after
  sending and streams that ended early may already have been processed and charged: the request is held as *outcome
  unknown* and is sent again only when you choose retry and confirm the possible duplicate charge.

The rule is one Qt-free object (`mg::ai::OnlineOfferPolicy`). It is checked by `core.online_offer` and, on the built
studio, by `mg_repo_check offline-probe pre-acceptance --studio <midigenesis_studio.exe>`, which launches the
studio with the offer pending and passes only with zero outbound endpoints and zero proxy attempts
(`release.offline_pre_acceptance`; polling observer, so a connection opened and closed between two 5 ms samples outside
the proxy path could be missed).

### Request layers

Until you accept the offer and a provider is enabled, the transport policy stays in its offline mode and every request
is refused before any connection (`net.offline`). When a role uses a provider, its request passes these layers,
outermost first, built by one provider factory:

1. **Validation.** Malformed requests stop before anything is counted or sent.
2. **Audit.** A hash-only record of the exchange (see "Audit records").
3. **Privacy.** Paths, e-mail addresses, keys and your Windows user and computer names are replaced by placeholders.
   Embedded raw media (audio or MIDI bytes, `data:` and `file:` URIs, long base64 runs) is refused before sending
   (`privacy.raw_media`).
4. **Budget.** Limits are checked before sending; with a workspace project the worst case is reserved first.
5. **Consent.** Claude and servers on other computers are contacted only with your consent for that destination and
   model; revoking cancels the request in flight and queued ones (`consent.revoked`).
6. **Account failover.** Only for Claude key-file accounts, and only when a key is rejected (HTTP 401 or 403).
7. **Adapter and guarded transport.** The network policy (allowlist, TLS, no redirects) is applied before any
   connection exists.

If you tick **Show the payload before sending** in the provider studio, you see the exact bytes; if anything differs
at the moment of sending, nothing is sent (`payload.mismatch`).

Everything a model returns is untrusted. Before musical code sees it, an answer that calls a tool not offered
(`response.unexpected_tool`), contains instruction-override text (`response.injection`), is malformed, oversized or
badly encoded is dropped. Locks, your approvals and the workspace service still apply to anything that passes.

## What is sent and what is not

**Sent:** the role's instructions, your brief or constraints (redacted), and a minimal musical context. A scoped
request carries the tempo, meter and key, the notes of the selected tracks in the selected bars, the chords and
sections there, and locks as constraints. With a role's curated tools, also the tool definitions and the tools'
results.

**Not sent:** API keys (they go only in the request header, never in the body), audio, project files, file paths,
e-mail addresses, the song title, track names and project metadata (unless you choose to share the title or track
names), tracks and regions you mark private (only how many items were withheld is sent), and the rest of the song
unless you turn on wider context, which adds summaries, never notes.

**Where it is kept:**

| Where | What | Who controls it |
|---|---|---|
| Your workspace project | Musical work, candidates, decisions, budget rows, audit rows; transcript text only if you switched transcripts on, encrypted | You |
| Your application data folder | Older per-session audit and transcript files (not saved by default) | You |
| A local model server on this computer | Whatever that server's own settings keep | You, through the server's settings |
| Anthropic (Claude) | Whatever Anthropic's terms say; quoted in the privacy notice | Anthropic and your agreement with it |
| An approved server on another computer | Unknown to MidiGenesis | That server's operator |

## Transcripts and retention

There are two transcript mechanisms. Both are **off by default**.

**Workspace transcripts** (Tools > Transcripts, for an open workspace project):

- When you switch them on, the project keeps the redacted request and answer text of each exchange, for a retention
  you choose from 1 to 365 days (30 suggested). The expiry of each transcript is fixed when it is saved; changing the
  retention later does not re-date existing ones.
- Text is encrypted with the Windows data protection API for your Windows account before it reaches the project file.
  If encryption is unavailable, the transcript is not saved at all; there is no plaintext path. A transcript is refused if redacting it
  again would still change it (for example, if a key were still in the text).
- The list shows metadata only and never decrypts. **Delete selected**, **Delete all** and **Delete expired** each ask
  first, with No as the default. Deleting overwrites the ciphertext with zeros and removes the row, and the database
  runs with secure delete on. It never touches the music, versions, candidates, history or the audit record.
- The ciphertext opens only for the same Windows account, normally on the same computer; with a roaming profile it
  may open on another computer of that account.
- Every control in the dialog can be reached by keyboard and has an accessible name.

**Older per-session files** (provider studio sessions): redacted JSON or encrypted audit files in your application data
folder, with a retention of 1 to 365 days when enabled; expired entries are purged and you can delete one session or
all of them.

**What deletion cannot reach.** Deleting in MidiGenesis does not reach copies that already exist elsewhere: earlier
backups or archives you made with transcripts included, files you copied, journal pages of the database that have not
been checkpointed yet, and anything the provider keeps under its own terms. Those copies can remain until you remove
them or until the provider's own rules apply.

**Local server log.** With the local server (LM Studio), LM Studio may keep its own log of your prompts and replies
(its `logSensitiveData` server setting); MidiGenesis's transcript, redaction and deletion settings do not cover that
log. The consent text and the privacy summary state this and show whether the setting reads as on, off or unknown;
see the [provider privacy notice](provider-privacy-notice.md#local-server-on-this-computer-lm-studio-and-qwen-example).

## Archives, backups and exports

- A **portable archive** (`.mgarchive`) is one file with a verified snapshot of the project. By default it carries no
  transcripts: the transcript tables and transcript settings are removed from the copy. A **protected** archive keeps
  transcripts as ciphertext only; it opens only for the same Windows account.
- **Backups** follow the same rule: transcripts are excluded unless you include them for that backup.
- **Project exports** never include transcripts or their settings.
- Archives and backups hold no API keys, account e-mail addresses or personal paths. The workspace itself stores only
  opaque provider profile ids, never credentials.
- An archive is written to a temporary name, verified, and only then given its final name; an existing file is never
  replaced.

## Credentials

- **Credential Manager.** The default home of a Claude API key is the Windows Credential Manager entry
  `MidiGenesis/claude-api-key`, for this Windows user on this computer. Keys are checked before storing (printable,
  20 to 512 characters, no spaces); a rejected value is not echoed. Deleting the key takes effect at once.
- **Key file (opt-in).** You can choose a plain-text key file with one account per block. It is plaintext at rest:
  keep it out of git and on your own computer. Only its path and the chosen account's e-mail are saved in settings.
- **Which key is used:** your explicit choice, then the first key-file account, then the Credential Manager key.
- **Masked and redacted.** Keys are shown as `sk-ant-…` plus the last four characters. Every loaded key is registered
  for redaction, so diagnostics, audit records and transcripts show a placeholder instead.
- **Never in projects.** Keys are never written to projects, exports, archives, logs or settings. A start-up migration
  moves any key found in old provider settings into Credential Manager and erases it from the settings file.

## Audit records

- Every exchange through a project chain adds one row: provider, model, profile id, mock flag, fingerprints (SHA-256)
  of the request and response, tool names, usage, outcome and failure code. Rows never hold prompts, answers, tool
  arguments, keys, e-mail addresses or paths.
- A row can be linked to the exact stored result, and the stored bytes re-hash to that fingerprint.
- MidiGenesis never edits or deletes audit rows; deleting transcripts leaves them intact. This protects against
  mistakes in the app, not against someone editing the file directly.

## Recorded fields

The session audit and the developer wire log store hashes, identities, counts, timings and outcomes by default. Prompt
and answer text is stored only when you switch transcripts on, and then redacted. The lists below are the exact JSON
fields written; `mg_repo_check audit-fields` (CTest `docs.audit_fields`) fails when they differ from
the lists in `include/midigenesis/ai/audit.h` and `tests/tools/real_validation.h`, and `core.provider_ops` and
`test_real_validation_connect` check the lists against the JSON actually written.

| List | Fields | Stored |
|---|---|---|
| `kAuditRecordFields` | `seq`, `provider`, `provider_kind`, `mock`, `model`, `schema_hash`, `request_hash`, `response_hash`, `tools`, `stop_reason`, `stop_reason_raw`, `latency_ms`, `failure_code`, `failure_kind`, `failure_status`, `request_id`, `usage`, `selection`, `pinned_model`, `pin_held`, `capability_probe`, `provider_class`, `runtime`, `weight_format`, `quantisation` | Every session audit record, by default. Hashes are SHA-256 fingerprints; `tools` holds tool names only; `request_id` is secret-redacted; `latency_ms` is the measured time of the provider call and is left out for older (format 1) audits, where it is unknown. `selection` says why the run's model was chosen (`pinned`, `newest`, `best_available` or `none`), `pinned_model` is the pinned id, `pin_held` is false only when a pinned run requested or was served another model (such a request is refused before it is sent), and `capability_probe` is always `not_probed`: MidiGenesis sends no probe request. `provider_class` is `mock`, `replay`, `local`, `cloud` or `offline`; `runtime`, `weight_format` and `quantisation` are the local-model configuration the run declared (redacted, at most 64 characters) on `local` records, `unknown` when a local run declared none and `not_applicable` for every other class; they are never probed. `studio audit export` writes a content-free JSON-lines copy (counts, codes and identities only; see [the studio command line](../cli/studio-cli.md)). |
| `kAuditRecordOptionalFields` | `requested_model` | Session audit record, only when the provider served a different model id than the one requested or pinned: the requested id, kept beside the served `model`. |
| `kAuditTranscriptFields` | `request`, `response_text`, `tool_calls`, `stop_reason`, `usage`, `redaction_altered` | Only with transcripts switched on, inside a `transcript` object of the record: the redacted request and answer text, tool calls with their arguments, and whether redaction changed the answer. |
| `kWireDispatchFields` | `event`, `id`, `target`, `provider`, `model`, `max_tokens`, `input_upper_estimate`, `tools_offered`, `turns`, `system_chars`, `worst_usd`, `utc` | Developer wire log of the real-provider validation tool, one line before each call. Counts only, no text. |
| `kWireResultFields` | `event`, `id`, `target`, `ok`, `request_id`, `response_model`, `stop_reason`, `usage_reported`, `input_tokens`, `output_tokens`, `cache_creation_tokens`, `cache_read_tokens`, `reasoning_tokens`, `tool_calls`, `wall_ms`, `charged_usd`, `utc` | Wire log, one line after each call. `wall_ms` is the measured time of the call. |
| `kWireResultOptionalFields` | `tool_names`, `window`, `failure_code`, `failure_kind`, `failure_message`, `http_status`, `failed_before_sending` | Wire log result line, only when they apply: tool names (no arguments), the window task label, and for a failure its code, kind, a secret-redacted message of at most 400 characters and the HTTP status. |

## Threat model alignment

The threats below are entries of the MG-144 register (`docs/lab/engineering/security/threat-register.json`); every test named here is
one the register lists for that threat. `mg_repo_check threat-model` (CTest `governance.threat_model`) checks
the register and that the generated model is current.

| Threat | What could go wrong | Tests |
|---|---|---|
| T09 | Silent network use or remote fallback | `test_consent::noRequestBeforeOptIn`, `test_consent::revokeCancelsInFlightAndQueuedWork`, `test_consent_dialog::showsEverythingAndDefaultsToDeny` |
| T10 | The API key is stored in plain text, written to a project or printed in logs | `test_credentials::secretNeverPersistedInPlaintext`, `test_credentials::claudeFailureTextIsRedacted` |
| T11 | Remote calls and their cost cannot be reviewed afterwards | `test_audit::recordsEveryExchange`, `test_audit::noTextWithoutTranscript` |
| T25 | A plain-text key file is committed or its keys leak | `policy.repo_hygiene`, `test_key_file::settingsPersistPathAndEmailOnly` |
| T26 | Workspace transcripts in plaintext, readable by another account, or deleted with the music | `test_transcript_dpapi::failingCipherStoresNothing`, `test_transcript_dpapi::dpapiRoundTripAndForeignContexts`, `test_transcript_controls::deletionKeepsSongCandidateHistoryAndAudit` |
| T27 | Archives, backups or exports leak transcripts or credentials | `test_workspace_portable_transcripts::defaultArchiveCarriesNoTranscript`, `test_workspace_portable_transcripts::protectedArchiveKeepsCiphertextOnly`, `test_transcript_controls::exportExclusionRule`, `test_workspace_archive::noSecretsOrPaths` |
| T28 | Reopening or resuming sends requests or grants consent | `test_consent_gate::resumeNeverReauthorizes`, `test_resume_routing_sqlite::toolLoopResumesAfterReopenAtEveryPoint`, `core.resume_routing_standalone` |
| T29 | Duplicate charges after a crash, or overspending through concurrent chains | `test_provider_budget_sqlite::twoHandlesCannotOverspend`, `test_provider_budget_sqlite::interruptedAttemptsRecoverAsUncertain`, `test_resume_routing_sqlite::linkedChargeSurvivesReopen` |
| T30 | A model with tools changes the song, writes main or calls tools not offered | `test_mcp_role_tools::toolLoopStagesProposalOnly`, `test_mcp_role_tools::notOfferedToolNeverRuns`, `core.workspace_service_standalone` |
| T31 | Project audit missing, untraceable or holding text | `test_provider_audit_sqlite::auditSurvivesRestartAndLinksExactResult`, `core.provider_audit_standalone` |
| T32 | A request carries private tracks, metadata or raw media | `test_context_minimization::privateRegionsNeverShared`, `test_context_minimization::privacyLayerRefusesRawMedia`, `test_context_chain::rawMediaRefusedBeforeTheAdapter` |

Open threats: T01 (prompt text widening a plan) and T20 (hostile MGL input) each still have a planned mitigation
owned by MG-150 in the register, so the generated model lists them as open. This guide does not call them mitigated.

## Limitations

- A real check with a second Windows account (that another account cannot open transcripts) is owner-only; automated
  tests stand in with a different entropy and foreign or damaged ciphertext.
- MidiGenesis cannot see what a local server forwards or what a provider retains.
- Audit rows protect against mistakes in the app, not against direct editing of the project file.
- The secure-delete behaviour covers the database file; copies made outside MidiGenesis, and the drive's own handling
  of overwritten blocks, are outside its control.

## Related documents

- [AI composer guide](../../../guides/ai-composer.md): local or cloud, modes, what is saved and when.
- [Provider privacy notice](provider-privacy-notice.md): recipients and what each provider says it keeps.
- [Provider operations](provider-operations.md): every pipeline layer in reference depth.
- [Threat model](../../engineering/security/threat-model.md) and [security reference](../../engineering/security/security.md).

## Source facts

Checked by `mg_repo_check guide-facts --guide privacy-security` (CTest `docs.guide_privacy_security`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| The factory builds one chain in a fixed layer order | `include/midigenesis/qt/provider_factory.h` | `validation -> audit` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | - |
| Offline mode refuses before any connection | `src/qt/llm.cpp` | `net.offline` | `tests/qt/test_netpolicy.cpp::offlineDefaultMakesZeroConnections` | `net.offline` |
| Nothing is contacted before the AI offer is accepted (MG-585) | `src/ai/provider/online_offer.cpp` | `offer.not_accepted` | `tests/core_standalone/online_offer_check.cpp::defaults` | `offer.not_accepted` |
| No automatic switch to another provider (MG-585) | `src/ai/provider/online_offer.cpp` | `offer.switch_refused` | `tests/core_standalone/online_offer_check.cpp::switches` | `offer.switch_refused` |
| Hosts must be on the allowlist | `src/qt/netpolicy.cpp` | `net.not_allowlisted` | `tests/qt/test_netpolicy.cpp::endpointTable` | `net.not_allowlisted` |
| Redaction wrapper before any adapter | `include/midigenesis/ai/privacy.h` | `class PrivacyFilteredProvider` | `tests/unit/test_privacy.cpp::filteredProviderSendsOnlyRedactedText` | - |
| Paths, e-mail addresses and personal terms are redacted | `src/ai/consent/privacy.cpp` | `[personal]` | `tests/unit/test_privacy.cpp::redactsEmailsSecretsAndPersonalTerms` | - |
| Raw media is refused before sending | `src/ai/consent/privacy.cpp` | `privacy.raw_media` | `tests/unit/test_context_minimization.cpp::privacyLayerRefusesRawMedia` | `privacy.raw_media` |
| Scoped context carries only the selection | `include/midigenesis/ai/context_scope.h` | `buildScopedContext` | `tests/unit/test_context_minimization.cpp::onlySelectionShared` | - |
| Private tracks and regions are never shared | `include/midigenesis/ai/context_scope.h` | `buildScopedContext` | `tests/unit/test_context_minimization.cpp::privateRegionsNeverShared` | - |
| Title, track names and metadata are withheld by default | `include/midigenesis/ai/context_scope.h` | `ScopedContext` | `tests/unit/test_context_minimization.cpp::metadataTitleAndNamesNeverByDefault` | - |
| Consent revocation cancels in-flight and queued requests | `src/qt/consent.cpp` | `consent.revoked` | `tests/qt/test_consent.cpp::revokeCancelsInFlightAndQueuedWork` | `consent.revoked` |
| The payload sent equals the approved preview | `src/qt/payload.cpp` | `payload.mismatch` | `tests/qt/test_payload_inspector.cpp::approvedPayloadIsSentByteForByte` | `payload.mismatch` |
| Answers calling tools not offered are dropped | `src/ai/provider/response_isolation.cpp` | `response.unexpected_tool` | `tests/unit/test_response_isolation.cpp::unexpectedToolDenied` | `response.unexpected_tool` |
| Instruction-override text is dropped | `src/ai/provider/response_isolation.cpp` | `response.injection` | `tests/unit/test_response_isolation.cpp::injectionDenied` | `response.injection` |
| Response limits can be tightened but never disabled | `include/midigenesis/ai/response_isolation.h` | `struct IsolationLimits` | `tests/unit/test_response_isolation.cpp::limitsAreBoundedNeverDisabled` | - |
| Workspace transcripts: retention 1 to 365 days | `include/midigenesis/workspace/transcripts.h` | `Status configure(bool enabled, int retentionDays);` | `core.transcript_vault_standalone` | `ws.transcript.retention` |
| No cipher, nothing stored | `include/midigenesis/workspace/transcripts.h` | `class TranscriptVault` | `tests/qt/test_transcript_dpapi.cpp::failingCipherStoresNothing` | - |
| The cipher is the Windows data protection API | `include/midigenesis/qt/transcript_cipher.h` | `class DpapiTranscriptCipher` | `tests/qt/test_transcript_dpapi.cpp::dpapiRoundTripAndForeignContexts` | - |
| Listing never decrypts | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::listAndDeleteWithoutDecrypting` | - |
| Deletion keeps music, history and audit | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::deletionKeepsSongCandidateHistoryAndAudit` | - |
| Transcript controls defaults and accessible names | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::defaultsApplyAndAccessibility` | - |
| Deleted text is overwritten; secure delete is on | `src/workspace_qt/sqlite_store.cpp` | `PRAGMA secure_delete = ON` | `tests/qt/test_transcript_dpapi.cpp::vaultOnWorkspaceFile` | - |
| Older per-session transcripts: retention 0 (off) to 365 days | `include/midigenesis/qt/transcripts.h` | `retentionDaysValid` | `tests/qt/test_privacy_payload.cpp::transcriptRetentionOffByDefault` | - |
| Older per-session transcripts can be purged and deleted | `include/midigenesis/qt/transcripts.h` | `class TranscriptStore` | `tests/qt/test_privacy_payload.cpp::transcriptPurgeAndDelete` | - |
| Exports exclude the transcript tables and settings | `src/workspace/transcripts.cpp` | `"provider_transcripts", "transcript_settings"` | `tests/gui/test_transcript_controls.cpp::exportExclusionRule` | - |
| Archives exclude transcripts by default | `include/midigenesis/workspace/archive.h` | `ArchiveTranscripts transcripts = ArchiveTranscripts::Excluded;` | `tests/workspace_qt/test_workspace_portable_transcripts.cpp::defaultArchiveCarriesNoTranscript` | - |
| A protected archive keeps ciphertext only | `include/midigenesis/workspace/archive.h` | `KeepProtected` | `tests/workspace_qt/test_workspace_portable_transcripts.cpp::protectedArchiveKeepsCiphertextOnly` | - |
| Backups exclude transcripts unless included | `include/midigenesis/workspace/backup.h` | `bool includeTranscripts = false;` | `tests/workspace_qt/test_workspace_backup.cpp::readOnlyOpenerAndTranscriptOptIn` | - |
| Archives hold no secrets or paths | `include/midigenesis/workspace/archive.h` | `exportArchive` | `tests/workspace_qt/test_workspace_archive.cpp::noSecretsOrPaths` | - |
| Workspace records never hold credentials | `include/midigenesis/workspace/store.h` | `credentials, API keys, account e-mail or personal paths` | `core.workspace_service_standalone` | - |
| Keys live in Credential Manager under one target | `include/midigenesis/qt/credentials.h` | `kClaudeCredentialTarget` | `tests/qt/test_credentials.cpp::roundTripAndDeleteInCredentialManager` | - |
| Invalid keys are refused before storing | `include/midigenesis/qt/credentials.h` | `validateApiKey` | `tests/qt/test_credentials.cpp::invalidKeyIsNeverStored` | - |
| Secrets are redacted from text | `include/midigenesis/qt/credentials.h` | `redactSecrets` | `tests/qt/test_credentials.cpp::redactionCoversKeysAndHeaders` | - |
| Key file: only path and e-mail persisted | `include/midigenesis/qt/keyfile.h` | `loadKeyFile` | `tests/qt/test_key_file.cpp::settingsPersistPathAndEmailOnly` | - |
| Key source precedence | `include/midigenesis/qt/keyfile.h` | `makeAccountCredentialSource` | `tests/qt/test_key_file.cpp::credentialSourcePrecedence` | - |
| Session audit records every exchange without text | `include/midigenesis/ai/audit.h` | `class RecordingProvider` | `tests/unit/test_audit.cpp::noTextWithoutTranscript` | - |
| Workspace audit is linked to the exact result | `include/midigenesis/workspace/provider_audit.h` | `class ProviderAuditLog` | `tests/workspace_qt/test_provider_audit_sqlite.cpp::auditSurvivesRestartAndLinksExactResult` | - |
