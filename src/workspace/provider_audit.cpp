// Provider audit persistence (MG-490). See include/midigenesis/workspace/provider_audit.h and
// specs/490-mg-490-audit-persistence/contracts/provider-audit.md.
#include "midigenesis/workspace/provider_audit.h"

#include "midigenesis/ai/record_text.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/revision_provenance.h"
#include "midigenesis/workspace/utc_time.h"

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
    {  // MG-2609: the build that wrote the row
        auto info = tx.value()->workspace();
        if (!info.ok()) return info.error();
        auto id = processIdGenerator().next<IdKind::Event>();
        if (!id.ok()) return id.error();
        Json p = Json::object();
        p["audit_id"] = Json(seq.value());
        p["build"] = recordedBuildJson(thisToolchain(), std::to_string(seq.value()));
        const std::optional<std::string> subject = info.value() ? std::optional<std::string>(info.value()->id.str()) : std::nullopt;
        if (auto s = tx.value()->appendEvent(EventRecord{id.value(), std::string(kAuditBuildEvent), subject, p.dump(), now()}); !s.ok()) return s.error();
    }
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return seq;
}

Result<AuditBuilds> auditBuilds(StoreReader& reader) {
    auto info = reader.workspace();
    if (!info.ok()) return info.error();
    AuditBuilds out;
    if (!info.value()) return out;
    auto events = reader.eventsFor(info.value()->id.str());
    if (!events.ok()) return events.error();
    for (const auto& e : events.value()) {
        if (e.kind != kAuditBuildEvent) continue;
        auto j = Json::parse(e.payload);
        const bool named = j.ok() && j->isObject() && j->asObject().size() == 2 && j.value()["audit_id"].isNumber();
        auto build = named ? recordedBuildFromJson(j.value()["build"], std::to_string(j.value()["audit_id"].asInt())) : std::nullopt;
        if (!build) {
            ++out.damaged;
            continue;
        }
        const std::int64_t seq = j.value()["audit_id"].asInt();
        if (!out.byRow.emplace(seq, std::move(*build)).second) out.repeated.insert(seq);  // MG-4643
    }
    return out;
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

Result<std::shared_ptr<WorkspaceStore>> OpenOnUseAuditPort::open() {
    if (!open_) return Result<std::shared_ptr<WorkspaceStore>>::fail("ws.store.closed", "no song workspace store is available for the provider audit");
    auto store = open_();
    if (!store.ok()) return store.error();
    if (!store.value()) return Result<std::shared_ptr<WorkspaceStore>>::fail("ws.store.closed", "the song workspace store could not be opened");
    return store;
}

Result<std::int64_t> OpenOnUseAuditPort::append(const ProviderAuditRecord& entry) {
    std::lock_guard lock(m_);
    auto store = open();
    if (!store.ok()) return store.error();
    return ProviderAuditLog(*store.value()).append(entry);
}

PersistentAuditProvider::PersistentAuditProvider(mg::ai::ModelProvider& inner, ProviderAuditPort& port, AuditBinding binding,
                                                 AttemptSource attemptSource)
    : inner_(inner), port_(port), binding_(std::move(binding)), attemptSource_(std::move(attemptSource)) {}

mg::ai::StructuredResponse PersistentAuditProvider::send(const mg::ai::StructuredRequest& req) {
    lastSeq_.reset();
    // MG-4314: the source names the last attempt. A request that was refused before the budget made none, so an attempt that is
    // the same before and after belongs to an earlier request and is not linked.
    const std::optional<ProviderAttemptId> before = attemptSource_ ? attemptSource_() : std::nullopt;
    mg::ai::StructuredResponse r = inner_.send(req);
    std::optional<ProviderAttemptId> attempt = attemptSource_ ? attemptSource_() : std::nullopt;
    if (attempt == before) attempt.reset();
    auto seq = port_.append(auditEntryFromExchange(binding_, inner_, req, r, attempt, utcNow()));
    if (seq.ok()) {
        lastSeq_ = seq.value();
        r.recordedExchange = seq.value();       // MG-4207: the result says which exchange it came from
        if (hook_) hook_(seq.value(), req, r);  // MG-4207: the answer is already final
    } else {
        ++failures_;
        lastError_ = seq.error();
    }
    return r;
}

std::optional<Error> PersistentAuditProvider::lastAuditError() const { return lastError_; }

// ---- MG-1718 audit hash chain ----
namespace {
void field(std::string& out, std::string_view name, const std::optional<std::string>& v) {
    out += name;
    if (!v) {
        out += "=-\n";
        return;
    }
    out += "=" + std::to_string(v->size()) + ":" + *v + "\n";
}
std::optional<std::string> num(const std::optional<std::int64_t>& v) {
    return v ? std::optional<std::string>(std::to_string(*v)) : std::nullopt;
}
}  // namespace

std::string auditChainText(std::string_view previous, const ProviderAuditRecord& e) {
    std::string tools;
    for (std::size_t i = 0; i < e.tools.size(); ++i) tools += (i ? "," : "") + e.tools[i];
    std::string t = "mg.audit.chain/1\nprev:" + std::string(previous) + "\n";
    field(t, "attempt_id", e.attempt ? std::optional<std::string>(e.attempt->str()) : std::nullopt);
    field(t, "session_label", e.sessionLabel);
    field(t, "role", e.role);
    field(t, "provider_profile", e.providerProfile);
    field(t, "provider_name", e.providerName);
    field(t, "provider_kind", e.providerKind);
    field(t, "mock", std::string(e.mock ? "1" : "0"));
    field(t, "model", e.model);
    field(t, "request_id", e.requestId);
    field(t, "schema_hash", e.schemaHash);
    field(t, "request_hash", e.requestHash);
    field(t, "response_hash", e.responseHash);
    field(t, "tools", tools);
    field(t, "stop_reason", e.stopReason);
    field(t, "outcome", std::string(auditOutcomeName(e.outcome)));
    field(t, "failure_kind", e.failureKind);
    field(t, "failure_code", e.failureCode);
    field(t, "http_status", std::to_string(e.httpStatus));
    field(t, "usage_known", std::string(e.usageKnown ? "1" : "0"));
    field(t, "input_tokens", num(e.inputTokens));
    field(t, "output_tokens", num(e.outputTokens));
    field(t, "created_at", formatUtc(e.createdAt));
    return t;
}

std::string auditChainHash(std::string_view previous, const ProviderAuditRecord& row) { return sha256Hex(auditChainText(previous, row)); }

std::string auditLinkText(std::string_view chain, const ProviderAuditRecord& e) {
    std::string t = "mg.audit.link/1\nchain:" + std::string(chain) + "\n";
    field(t, "result_hash", e.resultHash);
    field(t, "candidate_id", e.candidate ? std::optional<std::string>(e.candidate->str()) : std::nullopt);
    field(t, "revision_id", e.revision ? std::optional<std::string>(e.revision->str()) : std::nullopt);
    field(t, "linked_at", e.linkedAt ? std::optional<std::string>(formatUtc(*e.linkedAt)) : std::nullopt);
    return t;
}

std::string auditLinkHash(std::string_view chain, const ProviderAuditRecord& row) { return sha256Hex(auditLinkText(chain, row)); }

AuditChainReport verifyAuditChain(const std::vector<ProviderAuditRecord>& rows, const AuditBuilds& builds) {
    AuditChainReport r;
    std::optional<std::string> prev;  // set from the first chained row on
    auto broken = [&r](std::int64_t seq, const char* why) {
        r.status = "broken";
        r.brokenAt = seq;
        r.reason = why;
        return r;
    };
    auto named = builds.byRow.begin();  // the build records in number order, beside the rows
    for (const auto& e : rows) {
        if (named != builds.byRow.end() && named->first < e.seq) return broken(named->first, "row_missing");
        const bool witnessed = named != builds.byRow.end() && named->first == e.seq;
        if (witnessed) ++named;
        if (builds.repeated.count(e.seq)) return broken(e.seq, "row_missing");  // the number was given twice: a row is gone
        if (!e.chainHash) {
            if (prev || witnessed) return broken(e.seq, "chain_missing");
            if (e.linkHash) return broken(e.seq, "link_unexpected");
            ++r.unchained;
            continue;
        }
        if (!hex64(*e.chainHash)) return broken(e.seq, "chain_malformed");
        if (*e.chainHash != auditChainHash(prev ? *prev : kAuditChainGenesis, e)) return broken(e.seq, "chain_mismatch");
        if (e.resultHash) {
            if (!e.linkHash) return broken(e.seq, "link_missing");
            if (!hex64(*e.linkHash) || *e.linkHash != auditLinkHash(*e.chainHash, e)) return broken(e.seq, "link_mismatch");
        } else if (e.linkHash || e.linkedAt || e.candidate || e.revision) {
            return broken(e.seq, "link_unexpected");
        }
        prev = *e.chainHash;
        ++r.chained;
    }
    if (named != builds.byRow.end()) return broken(named->first, "row_missing");
    if (builds.damaged) {  // a row may be gone or emptied, and its witness cannot say so
        r.status = "incomplete";
        return r;
    }
    r.status = rows.empty() ? "empty" : r.chained ? "intact" : "unchecked";
    return r;
}

}  // namespace mg::ws
