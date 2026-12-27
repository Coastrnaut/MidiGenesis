# Contract: MG-2518 handoff launch and provenance

## 1. `applyHandoff` (extended)

Unchanged checks and switches (MG-461). After the last switch, one `orch.handoff.applied` event (schema
`mg.handoff.approval/1`, data-model.md) is appended in its own write transaction and returned as
`HandoffResult::approval`. A failure mid-way (MG-461 rule) records an approval for the tasks already moved, then
returns the error naming the failing task. `handoffApprovals(store, session)` lists approvals oldest first (read-only).

## 2. `launchAssignedTask`

```text
using ProviderResolver = std::function<ai::ModelProvider*(std::string_view profile)>;   // null = not configured
using LaunchWork = std::function<Result<IngestResult>(const ws::Snapshot& base, ai::ModelProvider* provider)>;
Result<LaunchResult> launchAssignedTask(ws::WorkspaceService& song, SessionService& sessions, const LaunchRequest& request,
                                        const ProviderResolver& resolve, const LaunchWork& work,
                                        ws::IdGenerator& ids = ws::processIdGenerator());
```

Order: load task → refuse done / in progress / unresolved → route from the current assignment → offline: provider null,
no consent; provider: `resolve(profile)` non-null else `orch.launch.not_configured`, `consentConfirmed` else
`orch.launch.consent` → approval match (named approval must list this task with the current version and profile, else
`orch.launch.stale_route`; unnamed: newest matching approval or none) → task running (system) → `work(base, provider)`
→ `storeIngestedCandidate` with provenance {role, route profile, model, mock = provider kind Mock, handoff stamp} → task
waiting_approval. Every refusal happens before `work` is called: nothing is sent. `work` receives only the resolved
provider. No retry, resend, fallback or switch on failure.

## 3. Candidate provenance JSON (`mg.candidate.record`, optional addition)

```json
"provenance": {"role": "bass_specialist", "providerProfile": "pp_aabbccddeeff0011", "model": "test-27b", "mock": true,
               "handoff": {"approval": "ha_0123456789abcdef", "assignment_version": 2, "scope_sha256": "<64 hex>"}}
```

`handoff` only when set; records without it are byte-identical to before. The previous profile never appears here.

## 4. Studio CLI `handoff show`

```text
mg studio handoff show --project <dir> --session <session id> [--json]
```

Read-only (no provider, no network, no write). JSON: `{"session": "...", "approvals": [<mg.handoff.approval/1>...]}`;
an unknown session → `orch.session.not_found`. Listed in the interface index (regenerated).
