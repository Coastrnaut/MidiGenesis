# Contract: session gate helpers (`midigenesis/orchestration/session_gate.h`, namespace `mg::orch`)

```cpp
// Canonical, deterministic JSON (mg.session.fingerprint/1): session {id, mode, status, stage, branch}; tasks sorted by
// plan key: {key, id, state, transitions, assignment_version, provider_profile}; decisions (count of mode.decision
// events of the session); main_hash and target_hash (content hashes of the branch heads).
// Errors: orch.session.not_found, orch.session.corrupt, ws.store.*.
Result<Json> sessionFingerprint(ws::WorkspaceService& song, const ws::SessionId& session);

struct RequestCensus {
    std::size_t attempts = 0;          // request-journal attempts
    std::size_t dispatched = 0;        // attempts currently in state dispatched
    std::map<std::string, std::size_t> byState;  // dispatch state name -> count
    std::size_t ledgerAttempts = 0;    // MG-485 provider-ledger attempts of every budget session
    bool operator==(const RequestCensus&) const = default;
};
Result<RequestCensus> requestCensus(ws::WorkspaceStore& store);  // read-only
```
