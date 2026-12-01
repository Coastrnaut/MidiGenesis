#pragma once
// Session integration gate helpers (MG-376). Contract: specs/376-mg-376-session-integration-gate/contracts/session-gate.md.
// Two read-only views used to prove that a durable song session resumes exactly after a crash, a provider switch and
// manual edits in every mode (guided, collaborative, autonomous): a canonical fingerprint of the session's durable
// records (task identities, plan keys, states, transition counts, assignment versions and provider profiles, the number
// of mode decisions, and the content hashes of main and of the session's target branch), and a census of the request
// journal and the provider ledger (attempts by dispatch state) so that "nothing was sent" is checkable. Nothing here
// writes, sends or retries. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <map>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kSessionFingerprintSchema = "mg.session.fingerprint/1";

// Errors: orch.session.not_found, orch.session.corrupt, orch.mode.record, ws.service.*, ws.store.*.
Result<Json> sessionFingerprint(ws::WorkspaceService& song, const ws::SessionId& session);

struct RequestCensus {
    std::size_t attempts = 0;                     // request-journal attempts (every session)
    std::size_t dispatched = 0;                   // attempts currently dispatched (a request may be in flight)
    std::map<std::string, std::size_t> byState;  // dispatch state name -> count
    std::size_t openLedgerAttempts = 0;           // MG-485 provider-ledger attempts reserved or dispatched
    bool operator==(const RequestCensus&) const = default;
};
// Read-only. Errors: ws.store.*.
Result<RequestCensus> requestCensus(ws::WorkspaceStore& store);

}  // namespace mg::orch
