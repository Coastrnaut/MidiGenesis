// Provider audit persistence (MG-490). See include/midigenesis/workspace/provider_audit.h and
// specs/490-mg-490-audit-persistence/contracts/provider-audit.md.
#include "midigenesis/workspace/provider_audit.h"

#include "midigenesis/ai/record_text.h"

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/workspace/writer_queue.h"

namespace mg::ws {
namespace {

bool printable(std::string_view s, std::size_t maxBytes, bool allowEmpty) {
    if ((!allowEmpty && s.empty()) || s.size() > maxBytes) return false;
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u > 0x7e || c == '@' || c == '\\') return false;
    }
    return true;
}
bool hex64(std::string_view s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool toolName(std::string_view s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    return true;
}

Status validate(const ProviderAuditRecord& e) {
    if (!printable(e.sessionLabel, 64, false) || !printable(e.role, 32, false) || !printable(e.providerProfile, 64, false) ||
        !printable(e.providerName, 64, false) || !printable(e.providerKind, 32, false) || !printable(e.model, 128, true) ||
        !printable(e.requestId, 128, true) || !printable(e.stopReason, 32, true) || !printable(e.failureKind, 32, true) ||
        !printable(e.failureCode, 64, true))
        return Status::fail("ws.audit.text", "audit labels must be bounded printable text without '@' or '\\'");
    if (!hex64(e.schemaHash) || !hex64(e.requestHash) || (e.responseHash && !hex64(*e.responseHash)))
        return Status::fail("ws.audit.hash", "audit fingerprints must be lowercase SHA-256 hex");
    if (e.tools.size() > kMaxAuditTools) return Status::fail("ws.audit.tools", "at most 64 tool names per entry");
    for (const auto& t : e.tools)
        if (!toolName(t)) return Status::fail("ws.audit.tools", "tool names must match [A-Za-z0-9_-]{1,64}");
    if ((e.outcome == AuditOutcome::Completed) != e.responseHash.has_value())
        return Status::fail("ws.audit.outcome", "a completed exchange has a response fingerprint and only a completed one does");
    if (e.httpStatus < 0 || e.httpStatus > 999) return Status::fail("ws.audit.outcome", "http status out of range");
    if (e.usageKnown != (e.inputTokens.has_value() && e.outputTokens.has_value()) || (e.inputTokens && *e.inputTokens < 0) ||
        (e.outputTokens && *e.outputTokens < 0))
        return Status::fail("ws.audit.usage", "token counts are present exactly when usage is known, and never negative");
    if (e.resultHash || e.candidate || e.revision || e.linkedAt)
        return Status::fail("ws.audit.linked", "a new entry carries no result link (use link())");
    return okStatus();
}

}  // namespace

std::string_view auditOutcomeName(AuditOutcome o) {
    switch (o) {
        case AuditOutcome::Completed: return "completed";
        case AuditOutcome::Failed: return "failed";
        case AuditOutcome::Refused: return "refused";
    }
    return "failed";
}
std::optional<AuditOutcome> auditOutcomeFromName(std::string_view name) {
    for (AuditOutcome o : {AuditOutcome::Completed, AuditOutcome::Failed, AuditOutcome::Refused})
        if (auditOutcomeName(o) == name) return o;
    return std::nullopt;
}

ProviderAuditRecord auditEntryFromExchange(const AuditBinding& b, const mg::ai::ModelProvider& provider, const mg::ai::StructuredRequest& req,
                                           const mg::ai::StructuredResponse& r, std::optional<ProviderAttemptId> attempt, UtcTime now) {
    using namespace mg::ai;
    ProviderAuditRecord e;
    e.attempt = attempt;
    e.sessionLabel = b.sessionLabel;
    e.role = b.role;
    e.providerProfile = b.providerProfile;
    e.providerName = (r.providerName.empty() ? provider.name() : r.providerName).substr(0, 64);
    // The real adapters are named "<kind>@<host:port>" (e.g. claude@api.anthropic.com); labels never hold '@' (no
    // e-mail-like text in the audit), so the separator is stored as '/'. Without this every real exchange was refused.
    for (char& c : e.providerName)
        if (c == '@' || c == '\\') c = '/';
    e.providerKind = providerKindName(provider.capabilities().kind);
    e.mock = provider.isMock() || r.isMock;
    e.model = (r.model.empty() ? req.model : r.model).substr(0, 128);
    e.requestId = boundedRedacted(r.requestId, kRecordIdBytes);  // MG-180: key-like strings never stored; MG-1080: UTF-8 safe cut
    e.schemaHash = requestSchemaHash(req);
    e.requestHash = requestHash(req);
    for (const auto& t : req.tools) e.tools.push_back(t.name);
    e.stopReason = stopReasonName(r.stopReason).substr(0, 32);
    if (r.ok) {
        e.outcome = AuditOutcome::Completed;
        e.responseHash = responseHash(r);
    } else {
        e.outcome = failedBeforeSending(r.failure) ? AuditOutcome::Refused : AuditOutcome::Failed;
        e.failureKind = failureKindName(r.failure.kind).substr(0, 32);
        e.failureCode = r.failure.code.substr(0, 64);
        e.httpStatus = r.failure.httpStatus >= 0 && r.failure.httpStatus <= 999 ? r.failure.httpStatus : 0;
    }
    if (r.usage.reported) {
        e.usageKnown = true;
        e.inputTokens = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens;
        e.outputTokens = r.usage.outputTokens;
    }
    e.createdAt = now;
    return e;
}

ProviderAuditLog::ProviderAuditLog(WorkspaceStore& store, Clock clock) : store_(&store), clock_(std::move(clock)) {}

UtcTime ProviderAuditLog::now() const { return clock_ ? clock_() : utcNow(); }

Result<std::int64_t> ProviderAuditLog::append(const ProviderAuditRecord& entry) {
    if (auto v = validate(entry); !v.ok()) return v.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    if (entry.attempt) {
        auto a = tx.value()->providerAttempt(*entry.attempt);
        if (!a.ok()) return a.error();
        if (!a.value()) return Result<std::int64_t>::fail("ws.audit.attempt", "unknown provider attempt " + entry.attempt->str());
    }
    auto seq = tx.value()->appendProviderAudit(entry);
    if (!seq.ok()) return seq.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return seq;
}

Status ProviderAuditLog::link(std::int64_t seq, const ResultLink& link) {
    if (!hex64(link.resultHash)) return Status::fail("ws.audit.hash", "the result fingerprint must be lowercase SHA-256 hex");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    StoreTransaction& t = *tx.value();
    auto e = t.providerAudit(seq);
    if (!e.ok()) return e.error();
    if (!e.value()) return Status::fail("ws.audit.entry", "no audit entry " + std::to_string(seq));
    if (e.value()->resultHash) return Status::fail("ws.audit.linked", "audit entry " + std::to_string(seq) + " is already linked");
    if (!t.blobs().contains(link.resultHash))
        return Status::fail("ws.audit.result", "the result " + link.resultHash + " is not stored in this workspace");
    if (link.candidate) {
        auto c = t.candidateExists(*link.candidate);
        if (!c.ok()) return c.error();
        if (!c.value()) return Status::fail("ws.audit.candidate", "unknown candidate " + link.candidate->str());
    }
    if (link.revision) {
        auto r = t.revision(*link.revision);
        if (!r.ok()) return r.error();
        if (!r.value()) return Status::fail("ws.audit.revision", "unknown revision " + link.revision->str());
    }
    if (auto s = t.linkProviderAudit(seq, link, now()); !s.ok()) return s;
    return t.commit();
}

Result<std::optional<ProviderAuditRecord>> ProviderAuditLog::entry(std::int64_t seq) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->providerAudit(seq);
}
Result<std::vector<ProviderAuditRecord>> ProviderAuditLog::entries(std::size_t limit) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->providerAuditEntries(limit);
}
Result<std::vector<ProviderAuditRecord>> ProviderAuditLog::forSession(std::string_view label) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->providerAuditForSession(label);
}
Result<std::vector<ProviderAuditRecord>> ProviderAuditLog::forResult(std::string_view resultHash) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->providerAuditForResult(resultHash);
}

Result<std::int64_t> QueuedAuditPort::append(const ProviderAuditRecord& entry) {
    return queue_.submit<std::int64_t>([entry](WorkspaceService& svc) { return ProviderAuditLog(svc.store()).append(entry); }).get();
}

PersistentAuditProvider::PersistentAuditProvider(mg::ai::ModelProvider& inner, ProviderAuditPort& port, AuditBinding binding,
                                                 AttemptSource attemptSource)
    : inner_(inner), port_(port), binding_(std::move(binding)), attemptSource_(std::move(attemptSource)) {}

mg::ai::StructuredResponse PersistentAuditProvider::send(const mg::ai::StructuredRequest& req) {
    lastSeq_.reset();
    mg::ai::StructuredResponse r = inner_.send(req);
    const std::optional<ProviderAttemptId> attempt = attemptSource_ ? attemptSource_() : std::nullopt;
    auto seq = port_.append(auditEntryFromExchange(binding_, inner_, req, r, attempt, utcNow()));
    if (seq.ok()) {
        lastSeq_ = seq.value();
    } else {
        ++failures_;
        lastError_ = seq.error();
    }
    return r;
}

std::optional<Error> PersistentAuditProvider::lastAuditError() const { return lastError_; }

}  // namespace mg::ws
