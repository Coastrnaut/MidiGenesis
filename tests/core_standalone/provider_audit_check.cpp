// Qt-free provider audit persistence check (MG-490): links only mg_core, runs in every preset including core-only.
// Append and read order; validation refusals (text, hashes, tool names, usage); one-time links to the exact musical
// result (stored blob, revision; candidates refused while the store has none); no prompt or answer text in any entry;
// the PersistentAuditProvider records success, provider failure and budget refusal, each with its MG-485 attempt.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>

#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

const char* kPromptMarker = "PROMPT-MARKER-7f3c";
const char* kAnswerMarker = "ANSWER-MARKER-9b1d";

class CountingProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:audit"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        if (fail) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Overloaded, "http.529", "overloaded", 529));
        ai::StructuredResponse r;
        r.ok = true;
        r.text = kAnswerMarker;
        r.providerName = name();
        r.isMock = true;
        r.model = "model-under-test";
        r.requestId = "req_0123456789";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.inputTokens = 12;
        r.usage.outputTokens = 7;
        r.usage.reported = true;
        return r;
    }
    int calls = 0;
    bool fail = false;
};

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "model-under-test";
    r.system = "system";
    r.turns.push_back(ai::ChatTurn{"user", kPromptMarker, {}, {}});
    ai::ToolDefinition t;
    t.name = "place_notes";
    t.description = "Place notes";
    t.inputSchema = mg::Json(mg::JsonObject{{"type", mg::Json("object")}});
    r.tools.push_back(t);
    r.maxTokens = 32;
    return r;
}

ProviderAuditRecord sampleEntry(const std::string& label = "song") {
    CountingProvider p;
    auto resp = p.send(request());
    return auditEntryFromExchange(AuditBinding{label, "melody", "prof_test"}, p, request(), resp, std::nullopt, utcNow());
}

bool containsText(const ProviderAuditRecord& e, const std::string& needle) {
    std::string all = e.sessionLabel + e.role + e.providerProfile + e.providerName + e.providerKind + e.model + e.requestId +
                      e.schemaHash + e.requestHash + e.responseHash.value_or("") + e.stopReason + e.failureKind + e.failureCode;
    for (const auto& t : e.tools) all += t;
    return all.find(needle) != std::string::npos;
}

int checkAppendAndValidation() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "audit").ok());
    ProviderAuditLog log(store);
    auto e = sampleEntry();
    CHECK(e.outcome == AuditOutcome::Completed && e.responseHash && e.tools.size() == 1 && e.tools[0] == "place_notes");
    CHECK(e.usageKnown && *e.inputTokens == 12 && *e.outputTokens == 7);
    CHECK(!containsText(e, kPromptMarker) && !containsText(e, kAnswerMarker));
    auto s1 = log.append(e);
    auto s2 = log.append(sampleEntry("other"));
    CHECK(s1.ok() && s2.ok() && s2.value() > s1.value());
    auto all = log.entries(10);
    CHECK(all.ok() && all->size() == 2 && all->front().seq == s1.value() && all->front().requestHash == e.requestHash);
    auto mine = log.forSession("song");
    CHECK(mine.ok() && mine->size() == 1);
    // Refusals: bad hash, bad tool name, too many tools, e-mail in a label, usage without the flag, unknown attempt.
    auto bad = e;
    bad.requestHash = "XYZ";
    CHECK(log.append(bad).error().code == "ws.audit.hash");
    bad = e;
    bad.tools = {"bad tool"};
    CHECK(log.append(bad).error().code == "ws.audit.tools");
    bad = e;
    bad.tools.assign(kMaxAuditTools + 1, "t");
    CHECK(log.append(bad).error().code == "ws.audit.tools");
    bad = e;
    bad.role = "a@b.invalid";
    CHECK(log.append(bad).error().code == "ws.audit.text");
    bad = e;
    bad.usageKnown = false;
    CHECK(log.append(bad).error().code == "ws.audit.usage");
    bad = e;
    bad.attempt = processIdGenerator().next<IdKind::ProviderAttempt>().value();
    CHECK(log.append(bad).error().code == "ws.audit.attempt");
    bad = e;
    bad.responseHash.reset();  // completed needs its response hash
    CHECK(log.append(bad).error().code == "ws.audit.outcome");
    CHECK(log.entries(10)->size() == 2);  // nothing refused was stored
    return 0;
}

int checkLinks() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "audit");
    CHECK(svc.ok());
    auto snap = svc->snapshot("main");
    CHECK(snap.ok());
    ProviderAuditLog log(store);
    auto seq = log.append(sampleEntry());
    CHECK(seq.ok());
    const std::string scoreHash = snap->revision.scoreHash;
    // Missing blob, missing revision, candidate (none exist yet) and malformed hash are refused.
    CHECK(log.link(seq.value(), ResultLink{std::string(64, 'a'), std::nullopt, std::nullopt}).error().code == "ws.audit.result");
    CHECK(log.link(seq.value(), ResultLink{"nothex", std::nullopt, std::nullopt}).error().code == "ws.audit.hash");
    CHECK(log.link(seq.value(), ResultLink{scoreHash, std::nullopt, processIdGenerator().next<IdKind::Revision>().value()}).error().code ==
          "ws.audit.revision");
    CHECK(log.link(seq.value(), ResultLink{scoreHash, processIdGenerator().next<IdKind::Candidate>().value(), std::nullopt}).error().code ==
          "ws.audit.candidate");
    CHECK(log.link(seq.value() + 100, ResultLink{scoreHash, std::nullopt, std::nullopt}).error().code == "ws.audit.entry");
    // The real link, then a second link is refused.
    CHECK(log.link(seq.value(), ResultLink{scoreHash, std::nullopt, snap->revision.id}).ok());
    CHECK(log.link(seq.value(), ResultLink{scoreHash, std::nullopt, std::nullopt}).error().code == "ws.audit.linked");
    auto found = log.forResult(scoreHash);
    CHECK(found.ok() && found->size() == 1 && found->front().seq == seq.value() && found->front().linkedAt);
    CHECK(found->front().revision && *found->front().revision == snap->revision.id);
    // The exact result: the stored bytes re-hash to the linked fingerprint.
    auto rd = store.read();
    CHECK(rd.ok());
    auto bytes = rd.value()->blobs().get(scoreHash, BlobKind::Score);
    CHECK(bytes.ok() && contentHash(BlobKind::Score, bytes.value()) == scoreHash);
    return 0;
}

int checkDecorator() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "audit").ok());
    BudgetLimitValues lim;
    lim.maxRequests = 2;
    CHECK(ProviderBudgetLedger(store).openSession("song", lim).ok());
    DirectBudgetPort budgetPort(store);
    DirectAuditPort auditPort(store);
    CountingProvider inner;
    PersistentBudgetProvider budget(inner, budgetPort, BudgetBinding{"song", "melody", "prof_test", ""});
    PersistentAuditProvider audited(budget, auditPort, AuditBinding{"song", "melody", "prof_test"}, [&] { return budget.lastAttempt(); });
    CHECK(audited.send(request()).ok);
    inner.fail = true;
    CHECK(!audited.send(request()).ok);
    auto refused = audited.send(request());  // budget exhausted: refused before the provider
    CHECK(!refused.ok && refused.failure.code == "budget.persistent_refused" && inner.calls == 2);
    CHECK(audited.auditFailures() == 0);
    ProviderAuditLog log(store);
    auto all = log.entries(10);
    CHECK(all.ok() && all->size() == 3);
    CHECK(all.value()[0].outcome == AuditOutcome::Completed && all.value()[0].attempt && all.value()[0].requestId == "req_0123456789");
    CHECK(all.value()[1].outcome == AuditOutcome::Failed && all.value()[1].failureCode == "http.529" && all.value()[1].httpStatus == 529 && all.value()[1].attempt);
    CHECK(all.value()[2].outcome == AuditOutcome::Refused && !all.value()[2].attempt && !all.value()[2].responseHash);
    for (const auto& e : all.value()) CHECK(!containsText(e, kPromptMarker) && !containsText(e, kAnswerMarker));
    // A failed append never changes the answer; it is counted.
    store.setReadOnly(true);
    inner.fail = false;
    CountingProvider other;
    PersistentAuditProvider ro(other, auditPort, AuditBinding{"song", "melody", "prof_test"});
    auto r = ro.send(request());
    CHECK(r.ok && r.text == kAnswerMarker && ro.auditFailures() == 1 && ro.lastAuditError());
    return 0;
}

}  // namespace

// The real adapters are named "<kind>@<host:port>"; their exchanges must be audited (real Claude and LM Studio runs of
// 2026-12-01 lost every row to ws.audit.text before the separator was mapped).
class RealNamedProvider : public CountingProvider {
public:
    explicit RealNamedProvider(std::string n) : n_(std::move(n)) {}
    std::string name() const override { return n_; }
    bool isMock() const override { return false; }

private:
    std::string n_;
};

int checkRealAdapterNames() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "audit").ok());
    ProviderAuditLog log(store);
    for (const char* n : {"claude@api.anthropic.com", "openai-compatible@127.0.0.1:1234"}) {
        RealNamedProvider p(n);
        auto resp = p.send(request());
        resp.providerName.clear();  // the adapter's own name is used
        resp.isMock = false;
        auto e = auditEntryFromExchange(AuditBinding{"song", "melody", "prof_test"}, p, request(), resp, std::nullopt, utcNow());
        CHECK(e.providerName.find('@') == std::string::npos && !e.mock);
        CHECK(log.append(e).ok());
    }
    auto all = log.entries(10);
    CHECK(all.ok() && all->size() == 2 && all->front().providerName == "claude/api.anthropic.com" &&
          all->back().providerName == "openai-compatible/127.0.0.1:1234");
    return 0;
}

MG_TEST_MAIN(provider_audit_core_check) {
    try {
        if (checkRealAdapterNames()) return 1;
        if (checkAppendAndValidation()) return 1;
        if (checkLinks()) return 1;
        if (checkDecorator()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("provider_audit_check: OK\n");
    return 0;
}
