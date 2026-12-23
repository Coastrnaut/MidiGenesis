// MG-496 provider integration gate. End-to-end evidence over the provider routing group (MG-482..MG-494) and the
// curated MCP role tools (MG-361, owner amendment 2026-12-01), on a real SQLite project file that is closed and
// reopened: offline work with no provider; a Claude-like request with consent, workspace budget (charged once across
// journal and ledger), audit and a stored proposal; consent revocation; a rate-limit pause switched by the person to a
// local Qwen-like provider; curated tool loops for both providers (offered tools only, bounds, audit rows with tool
// names, staged proposals on draft branches, lock, stale-base and grant refusals); tool use stopped by consent
// revocation and budget exhaustion; every durable record identical after reopen. Every provider is a scripted mock
// installed through the factory's adapter seam (protocol evidence only, never model evidence); the process-wide
// transport counters prove that no network attempt was made. The optional real smoke is owner-pending (not run).
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {

constexpr const char* kClaudeProfile = "pp_c1a0de00c1a0de00";
constexpr const char* kQwenProfile = "pp_0a3e000000000027";
constexpr const char* kClaudeModel = "claude-opus-5-5";
constexpr const char* kQwenModel = "qwen/qwen3.8-27b";
constexpr const char* kRole = "bass_specialist";
const std::string kPrompt = "Tighten the bass line of the verse.";

// ---------------- what the gate saw (printed by gateReport) ----------------
struct Tally {
    TransportCounters start;
    int claudeExchanges = 0;
    int qwenExchanges = 0;
    std::map<std::string, int> refusals;
    std::map<std::string, std::size_t> durable;
    bool identicalAfterReopen = true;
    int slotsPassed = 0;
};
Tally& tally() {
    static Tally t;
    return t;
}

Json parse(const std::string& s) { return Json::parse(s).value(); }
StructuredResponse toolUse(std::vector<ToolCall> calls) {
    StructuredResponse r;
    r.ok = true;
    r.toolCalls = std::move(calls);
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {40, 10, 0, 0, true};
    return r;
}
StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {60, 20, 0, 0, true};
    return r;
}

PriceTable prices() {
    PriceTable p;
    for (const char* m : {kClaudeModel, kQwenModel}) {
        ModelPrice mp;
        mp.model = m;
        mp.inputPerMTok = std::string(m) == kQwenModel ? 0.0 : 5.0;
        mp.outputPerMTok = std::string(m) == kQwenModel ? 0.0 : 25.0;
        (void)p.set(mp);
    }
    return p;
}

// A project file with the session-mode song (20 bars, Bass track), one plain task and a provider budget.
struct Project {
    QTemporaryDir dir;
    std::string path;
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    ws::IdGenerator ids;
    ws::TaskId task;
    ws::SessionId session;
    std::vector<std::string> budgetLabels;

    Project() : path(dir.filePath(QStringLiteral("gate.sqlite")).toUtf8().toStdString()) {}
    ws::WorkspaceStore& open(bool readOnly = false) {
        if (!store) {
            ws::SqliteOptions o;
            o.readOnly = readOnly;
            auto s = ws::SqliteWorkspaceStore::open(path, o);
            if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
            store = std::move(s).take();
        }
        return *store;
    }
    void close() { store.reset(); }
    ws::WorkspaceService service() { return ws::WorkspaceService::open(open(), ids).take(); }

    std::string setup(std::int64_t maxRequests = 0, const std::string& label = "gate-song") {
        auto svc = ws::WorkspaceService::create(open(), "provider gate", ids);
        if (!svc.ok()) return "create: " + svc.error().code;
        auto person = ws::DocumentBridge::attach(svc.value());
        if (!person.ok()) return "bridge: " + person.error().code;
        if (auto e = person.value().edit(mgtest::modeSong(), "seed"); !e.ok()) return "seed: " + e.error().code;
        auto head = svc.value().snapshot("main");
        if (!head.ok()) return "snapshot";
        auto tx = std::move(open().write()).take();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = ids.next<ws::IdKind::Task>().value();
        tr.session = s.id;
        tr.role = kRole;
        tr.baseRevision = head->revision.id;
        tr.providerProfile = kClaudeProfile;
        tr.createdAt = tr.updatedAt = t;
        if (!tx->insertSession(s).ok() || !tx->insertTask(tr).ok() || !tx->commit().ok()) return "task";
        tx.reset();
        session = s.id;
        task = tr.id;
        return openBudget(label, maxRequests);
    }
    std::string openBudget(const std::string& label, std::int64_t maxRequests) {
        ws::BudgetLimitValues lim;
        lim.maxRequests = maxRequests;
        lim.maxCostMicros = 50'000'000;
        if (!ws::ProviderBudgetLedger(open(), ids).openSession(label, lim).ok()) return "budget";
        budgetLabels.push_back(label);
        return {};
    }
};

// Canonical text of every durable record the provider pipeline and the tool loops produce.
std::string fingerprint(ws::WorkspaceStore& store, const std::vector<std::string>& labels, std::map<std::string, std::size_t>* counts = nullptr) {
    auto rd = std::move(store.read()).take();
    std::string out;
    auto events = rd->events(1000000).value();
    std::size_t loopRecords = 0;
    for (const auto& e : events) {
        out += "E|" + e.id.str() + "|" + e.kind + "|" + e.subject.value_or("") + "|" + e.payload + "\n";
        if (e.kind.rfind("toolloop.", 0) == 0) ++loopRecords;
    }
    for (const auto& b : rd->branches().value())
        out += "B|" + b.name + "|" + std::string(ws::branchKindName(b.kind)) + "|" + (b.head ? b.head->str() : "") + "\n";
    std::size_t ledger = 0;
    for (const auto& l : labels) {
        auto sb = rd->sessionBudget(l).value();
        if (!sb) continue;
        for (const auto& a : rd->providerAttempts(sb->id).value()) {
            ++ledger;
            const auto c = ws::attemptCharge(a);
            out += "L|" + a.id.str() + "|" + std::string(ws::attemptStateName(a.state)) + "|" + a.providerProfile + "|" +
                   std::to_string(c.costMicros.value_or(-1)) + "|" + a.failureCode + "\n";
        }
    }
    auto audit = rd->providerAuditEntries(1000000).value();
    for (const auto& a : audit) {
        std::string tools;
        for (const auto& t : a.tools) tools += t + ",";
        out += "A|" + std::to_string(a.seq) + "|" + (a.attempt ? a.attempt->str() : "") + "|" + a.providerName + "|" + tools + "|" +
               a.failureCode + "|" + a.requestHash + "|" + a.responseHash.value_or("") + "\n";
    }
    auto attempts = rd->attempts(std::nullopt, 1000000).value();
    for (const auto& a : attempts) {
        auto e = rd->journalEntry(a.id).value();
        out += "J|" + a.id.str() + "|" + std::string(ws::dispatchStateName(a.state)) + "|" +
               (e && e->providerAttempt ? e->providerAttempt->str() : "") + "\n";
    }
    auto proposals = rd->proposals(std::nullopt, 1000000).value();
    for (const auto& p : proposals) out += "P|" + p.id.str() + "|" + std::string(ws::proposalStatusName(p.status)) + "\n";
    if (counts) {
        (*counts)["events"] = events.size();
        (*counts)["ledger_attempts"] = ledger;
        (*counts)["audit_rows"] = audit.size();
        (*counts)["journal_attempts"] = attempts.size();
        (*counts)["proposals"] = proposals.size();
        (*counts)["tool_loop_records"] = loopRecords;
    }
    return out;
}

// Factory with scripted Claude-like and Qwen-like adapters (labelled mocks) and the standard workspace bindings.
struct Pipeline {
    ProviderFactory factory;
    std::vector<StructuredResponse> claudeScript{endTurn("ok")};
    std::vector<StructuredResponse> qwenScript{endTurn("ok")};
    std::vector<ScriptedModelProvider*> claudeMocks, qwenMocks;
    QTemporaryDir consentDir;
    std::unique_ptr<ConsentStore> consent;
    ConsentRequest claudeConsent;

    Pipeline() {
        consent = std::make_unique<ConsentStore>(consentDir.filePath(QStringLiteral("consent.ini")));  // never the user's settings
        claudeConsent.providerName = QStringLiteral("claude@api.anthropic.com");
        claudeConsent.destination = QStringLiteral("https://api.anthropic.com:443");
        claudeConsent.dataCategories = defaultDataCategories();
        claudeConsent.model = QString::fromLatin1(kClaudeModel);
        claudeConsent.maxOutputTokensPerRequest = 4096;
        factory.setAdapterBuilder([this](const AdapterSpec& s) -> std::unique_ptr<ModelProvider> {
            if (s.claude) {
                auto p = std::make_unique<ScriptedModelProvider>("claude-mock", claudeCapabilities(), claudeScript);
                claudeMocks.push_back(p.get());
                return p;
            }
            auto p = std::make_unique<ScriptedModelProvider>("qwen-mock", localCompatibleCapabilities(false), qwenScript);
            qwenMocks.push_back(p.get());
            return p;
        });
    }
    int claudeCalls() const {
        int n = 0;
        for (auto* m : claudeMocks) n += m->calls();
        return n;
    }
    int qwenCalls() const {
        int n = 0;
        for (auto* m : qwenMocks) n += m->calls();
        return n;
    }

    Result<std::unique_ptr<ProviderChain>> claude(ws::WorkspaceStore& store, const std::string& label) {
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::ComposerSession;
        ClaudeConfig c;
        c.model = QString::fromLatin1(kClaudeModel);
        c.maxTokens = 512;
        o.claude = c;
        o.consentStore = consent.get();
        o.consentRequest = claudeConsent;
        bind(o, store, label, kClaudeProfile);
        return factory.build(std::move(o));
    }
    Result<std::unique_ptr<ProviderChain>> qwen(ws::WorkspaceStore& store, const std::string& label) {
        ProviderChainOptions o;
        o.entry = ProviderEntryPoint::StudioComposeLocal;
        LlmEndpointConfig c;
        c.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
        c.model = QString::fromLatin1(kQwenModel);
        c.maxTokens = 512;
        o.local = c;
        bind(o, store, label, kQwenProfile);
        return factory.build(std::move(o));
    }

private:
    void bind(ProviderChainOptions& o, ws::WorkspaceStore& store, const std::string& label, const char* profile) {
        o.retryOwner = RetryOwner::DurablePolicy;  // MG-494: retries belong to the durable policy only
        o.prices = prices();
        o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(store), label, kRole, profile};
        o.persistentAudit = ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(store), label, kRole, profile};
        o.failoverPolicy = ProviderChainOptions::FailoverPolicy{std::make_shared<ws::DirectPausePort>(store)};
    }
};

StructuredRequest roleRequest(const char* model) {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = model;
    r.system = "You are the bass specialist.";
    r.turns = {{"user", kPrompt, {}, {}}};
    r.maxTokens = 512;
    return r;
}

// The song_propose input for `score` against `token`.
Json proposeInput(const std::string& token, const Composition& score, const std::string& reason) {
    Json p = Json::object();
    p["base_revision"] = Json(token);
    p["score"] = Json(toJson(score).dump());
    p["reason"] = Json(reason);
    return p;
}

[[maybe_unused]] std::size_t auditRowsFor(ws::WorkspaceStore& store, const std::string& label) {
    return std::move(store.read()).take()->providerAuditForSession(label).value().size();
}

ws::DurableLoopOptions loopOptions() {
    ws::DurableLoopOptions o;
    o.loop.maxIterations = 4;
    o.loop.maxToolCallsPerTurn = 2;
    o.rerunSafe = [](std::string_view t) { return t == "song_read" || t == "song_info" || t == "song_history"; };
    return o;
}

}  // namespace

class TestProviderIntegrationGate : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { tally().start = transportCounters(); }

    // Offline: no provider configured; the deterministic planner and generators compose a song; no network.
    void offlineNeedsNoNetwork() {
        const auto before = transportCounters();
        FallbackReport report;
        auto plan = planWithFallback(nullptr, "A short pop song in E minor with a driving bass line.", 1, 7, &report);
        QVERIFY(plan.ok());
        QVERIFY(!report.usedProvider);
        auto song = gen::composeSong(requestFromPlan(plan.value(), 7));
        QVERIFY(song.ok());
        QVERIFY(!song.value().tracks.empty());
        const auto after = transportCounters();
        QCOMPARE(after.attempts, before.attempts);
        QCOMPARE(after.hostLookups, before.hostLookups);
        QCOMPARE(after.networkObjects, before.networkObjects);
        ++tally().slotsPassed;
    }

    // A Claude-like role request: consent, linked budget charge (journal = ledger), audit row, stored proposal;
    // revocation refuses before the adapter at no charge; every record identical after reopen (also read-only).
    void claudeRequestConsentRevokeAndDurability() {
        Project proj;
        const std::string err = proj.setup();
        QVERIFY2(err.empty(), err.c_str());
        Pipeline pipe;
        pipe.claudeScript = {endTurn("{\"note\":\"bass tightened\"}")};
        auto& store = proj.open();
        auto chain = pipe.claude(store, "gate-song");
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        // Without consent nothing reaches the adapter (and nothing is charged).
        const auto req = roleRequest(kClaudeModel);
        auto refused = chain.value()->send(req);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.failure.kind, FailureKind::ConsentRequired);
        QCOMPARE(pipe.claudeCalls(), 0);
        ++tally().refusals["consent"];
        pipe.consent->grant(pipe.claudeConsent, ConsentScope::Session);
        auto chain2 = pipe.claude(store, "gate-song");  // a fresh chain after the grant
        QVERIFY(chain2.ok());

        ws::RequestJournal journal(store, proj.ids);
        auto reservation = chain2.value()->reservationFor(req);
        QVERIFY(reservation.ok());
        ws::DirectBudgetPort port(store, proj.ids);
        ws::IntentInput in;
        in.task = proj.task;
        in.requestDigest = std::string(64, 'a');
        auto linked = ws::recordLinkedIntent(journal, port, reservation.value(), in);
        QVERIFY2(linked.ok(), linked.ok() ? "" : linked.error().message.c_str());
        QVERIFY(chain2.value()->adoptReservation(linked.value().reservation.id).ok());
        StructuredResponse answer;
        QVERIFY(journal.dispatch(linked.value().intent.attempt, [&](ws::DispatchPermit p) -> Status {
            if (auto c = p.consume(); !c.ok()) return c;
            answer = chain2.value()->send(req);
            return okStatus();
        }).ok());
        QVERIFY2(answer.ok, answer.failure.message.c_str());
        QCOMPARE(pipe.claudeCalls(), 1);
        ++tally().claudeExchanges;
        // The validated result is stored durably as a proposal (receipt) before anything shows it.
        auto svc = proj.service();
        auto head = svc.snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch -= 1;
        auto proposed = ws::envelopeWithScore(head.envelope, changed, "bass tightened");
        QVERIFY(proposed.ok());
        ws::ReceiptInput receipt;
        receipt.attempt = linked.value().intent.attempt;
        receipt.proposed = proposed.value();
        receipt.provenance = R"({"role":"bass_specialist","profile":"pp_c1a0de00c1a0de00","model":"claude-mock"})";
        auto stored = journal.recordReceipt(receipt);
        QVERIFY2(stored.ok(), stored.ok() ? "" : stored.error().message.c_str());
        // Charged once across both views; one audit row.
        ws::ProviderBudgetLedger ledger(store, proj.ids);
        auto usage = ledger.usage("gate-song").value();
        QCOMPARE(usage.attempts, 2);               // the refused attempt (unsent: released, free) and the sent one
        QCOMPARE(usage.requests, std::int64_t{1});  // only the sent request is charged
        QCOMPARE(journal.accountedMicros(proj.session, "gate-song").value(), usage.knownCostMicros);
        QCOMPARE(journal.budgetUsage(proj.session).value().countedMicros, usage.knownCostMicros);

        // Revoke: the next request is refused before the adapter and costs nothing.
        const auto chargedBefore = usage.knownCostMicros;
        pipe.consent->revoke(pipe.claudeConsent);
        auto afterRevoke = chain2.value()->send(req);
        QVERIFY(!afterRevoke.ok);
        QCOMPARE(afterRevoke.failure.kind, FailureKind::ConsentRequired);
        QCOMPARE(pipe.claudeCalls(), 1);
        ++tally().refusals["consent"];
        QCOMPARE(ledger.usage("gate-song").value().knownCostMicros, chargedBefore);
        QCOMPARE(journal.availableProposals(10).value().size(), std::size_t{1});

        // Durability: every record identical after close and reopen, and in a read-only second instance.
        std::map<std::string, std::size_t> counts;
        const std::string before = fingerprint(store, proj.budgetLabels, &counts);
        QVERIFY(counts["audit_rows"] >= 3);
        proj.close();
        const std::string reopened = fingerprint(proj.open(), proj.budgetLabels);
        QCOMPARE(reopened, before);
        proj.close();
        auto& ro = proj.open(true);
        QCOMPARE(fingerprint(ro, proj.budgetLabels), before);
        ws::RequestJournal roJournal(ro, proj.ids);
        ws::IntentInput roIn;
        roIn.task = proj.task;
        roIn.requestDigest = std::string(64, 'b');
        roIn.reserveMicros = 1;
        QVERIFY(!roJournal.recordIntent(roIn).ok());
        proj.close();
        QCOMPARE(fingerprint(proj.open(), proj.budgetLabels), before);
        tally().identicalAfterReopen = tally().identicalAfterReopen && reopened == before;
        for (const auto& [k, v] : counts) tally().durable[k] += v;
        ++tally().slotsPassed;
    }

    // A rate limit pauses the Claude-like work (no automatic retry, no other account or provider); the person switches
    // it to the local Qwen-like provider with that provider's consent confirmed; exactly one request goes there.
    void pauseThenSwitchToLocal() {
        Project proj;
        const std::string err = proj.setup();
        QVERIFY2(err.empty(), err.c_str());
        Pipeline pipe;
        StructuredResponse limited;
        limited.failure = makeFailure(FailureKind::RateLimited, "http.429", "rate limited", 429, 1000);
        limited.failure.retryable = true;
        pipe.claudeScript = {limited};
        pipe.qwenScript = {endTurn("{\"note\":\"done locally\"}")};
        pipe.consent->grant(pipe.claudeConsent, ConsentScope::Session);
        auto& store = proj.open();
        auto claude = pipe.claude(store, "gate-song");
        QVERIFY(claude.ok());
        auto r = claude.value()->send(roleRequest(kClaudeModel));
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, FailureKind::RateLimited);
        QCOMPARE(pipe.claudeCalls(), 1);  // never retried
        ++tally().claudeExchanges;
        ws::ProviderPauseLog pauses(store, proj.ids);
        auto pending = pauses.pending().value();
        QCOMPARE(pending.size(), std::size_t{1});
        ws::PauseResolution sw;
        sw.choice = PauseChoice::SwitchProvider;
        sw.targetProfile = kQwenProfile;
        QCOMPARE(pauses.resolve(pending[0].attempt, sw, ws::Actor::agent("bass")).error().code, std::string("ws.pause.not_authorized"));
        QCOMPARE(pauses.resolve(pending[0].attempt, sw, ws::Actor::user()).error().code, std::string("ws.pause.consent"));
        ++tally().refusals["consent"];
        sw.consentConfirmed = true;
        QVERIFY(pauses.resolve(pending[0].attempt, sw, ws::Actor::user()).ok());
        QVERIFY(pauses.pending().value().empty());
        // MG-494: the unfinished orchestration task is reassigned to the local profile by the person (consent confirmed).
        {
            auto svc = proj.service();
            QVERIFY(svc.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            orch::SessionService sessions(store, proj.ids, mgtest::StepClock{});
            auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1");
            QVERIFY(sid.ok());
            std::optional<ws::TaskId> target;
            for (const auto& t : sessions.load(sid.value()).value().tasks) {
                const auto* role = orch::findRoleProfile(t.record.role);
                if (!target && t.state == orch::TaskState::Queued && role && role->mayUseProvider) target = t.record.id;
            }
            QVERIFY(target.has_value());
            orch::ResumeRouter router(store, proj.ids, mgtest::StepClock{});
            const int claudeBefore = pipe.claudeCalls();
            auto noConsent = router.switchProvider(*target, kQwenProfile, false, ws::Actor::user());
            QVERIFY(!noConsent.ok());
            QCOMPARE(QString::fromStdString(noConsent.error().code), QStringLiteral("orch.resume.consent"));
            ++tally().refusals["consent"];
            auto switched = router.switchProvider(*target, kQwenProfile, true, ws::Actor::user());
            QVERIFY2(switched.ok(), switched.ok() ? "" : switched.error().message.c_str());
            QCOMPARE(switched.value().assignment.providerProfile, std::string(kQwenProfile));
            QCOMPARE(pipe.claudeCalls(), claudeBefore);
            QCOMPARE(pipe.qwenCalls(), 0);  // a switch sends nothing
        }
        auto qwen = pipe.qwen(store, "gate-song");
        QVERIFY(qwen.ok());
        auto q = qwen.value()->send(roleRequest(kQwenModel));
        QVERIFY2(q.ok, q.failure.message.c_str());
        QCOMPARE(pipe.qwenCalls(), 1);
        QCOMPARE(pipe.claudeCalls(), 1);
        ++tally().qwenExchanges;
        // Separate, complete records per provider profile.
        auto rows = ws::ProviderBudgetLedger(store, proj.ids).attempts("gate-song").value();
        QCOMPARE(rows.size(), std::size_t{2});
        QCOMPARE(rows[0].providerProfile, std::string(kClaudeProfile));
        QCOMPARE(rows[1].providerProfile, std::string(kQwenProfile));
        QVERIFY(rows[1].state == ws::AttemptState::Completed);
        std::map<std::string, std::size_t> counts;
        const std::string before = fingerprint(store, proj.budgetLabels, &counts);
        proj.close();
        const std::string after = fingerprint(proj.open(), proj.budgetLabels);
        QCOMPARE(after, before);
        tally().identicalAfterReopen = tally().identicalAfterReopen && after == before;
        for (const auto& [k, v] : counts) tally().durable[k] += v;
        ++tally().slotsPassed;
    }

    void curatedToolLoopClaude() { curatedToolLoop(true); }
    void curatedToolLoopQwen() { curatedToolLoop(false); }

    // Lock, stale-base and grant checks: proposals against a locked track or an old base are refused; a role without
    // the propose grant is never offered the propose tool.
    void toolLoopLockAndGrantChecks() {
        Project proj;
        const std::string err = proj.setup();
        QVERIFY2(err.empty(), err.c_str());
        auto& store = proj.open();
        auto svc = proj.service();
        const auto oldHead = svc.snapshot("main").value();
        // The person locks the Bass track.
        {
            auto person = ws::DocumentBridge::attach(svc).take();
            Composition locked = oldHead.envelope.score;
            locked.tracks[0].locked = true;
            QVERIFY(person.edit(locked, "lock bass").ok());
        }
        const auto head = svc.snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        Pipeline pipe;
        pipe.qwenScript = {toolUse({{"call_1", "song_propose", proposeInput(oldHead.token.str(), changed, "stale")}}),
                           toolUse({{"call_2", "song_propose", proposeInput(head.token.str(), changed, "locked")}}), endTurn("could not")};
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, kRole, svc, run);
        QVERIFY(tools.ok());
        auto chain = pipe.qwen(store, "gate-song");
        QVERIFY(chain.ok());
        auto loop = ws::runDurableToolLoop(store, proj.task, "lock-check", *chain.value(), roleRequest(kQwenModel), tools.value(), loopOptions(), proj.ids);
        QVERIFY(loop.ok());
        QVERIFY2(loop.value().result.ok, loop.value().result.failure.message.c_str());
        const auto& turns = loop.value().result.transcript;
        QVERIFY(turns.size() >= 5);
        QVERIFY(turns[2].toolResults[0].isError && turns[2].toolResults[0].content.find("stale") != std::string::npos);
        QVERIFY(turns[4].toolResults[0].isError && turns[4].toolResults[0].content.find("lock") != std::string::npos);
        QVERIFY(run.proposals.empty());
        ++tally().refusals["stale"];
        ++tally().refusals["locked"];
        QCOMPARE(svc.snapshot("main").value().token.str(), head.token.str());
        tally().qwenExchanges += pipe.qwenCalls();
        // Grant: the independent critic is never offered song_propose; a call to it runs nothing.
        mcp::RoleToolRun criticRun;
        auto critic = mcp::buildRoleClientTools(reg, "independent_critic", svc, criticRun).value();
        for (const auto& t : critic) QVERIFY(t.definition.name != "song_propose");
        Pipeline pipe2;
        pipe2.qwenScript = {toolUse({{"call_9", "song_propose", proposeInput(head.token.str(), changed, "no grant")}}), endTurn("x")};
        auto chain2 = pipe2.qwen(store, "gate-song");
        QVERIFY(chain2.ok());
        auto denied = ws::runDurableToolLoop(store, proj.task, "grant-check", *chain2.value(), roleRequest(kQwenModel), critic, loopOptions(), proj.ids);
        QVERIFY(denied.ok());
        QVERIFY(!denied.value().result.ok);
        QVERIFY(criticRun.calls.empty() && criticRun.proposals.empty());
        ++tally().refusals["grant"];
        tally().qwenExchanges += pipe2.qwenCalls();
        ++tally().slotsPassed;
    }

    // Tool use never bypasses consent or budget: a revocation during the loop and an exhausted budget stop the next
    // turn before the adapter, and no further tool runs.
    void toolLoopNeverBypassesConsentOrBudget() {
        Project proj;
        const std::string err = proj.setup();
        QVERIFY2(err.empty(), err.c_str());
        auto& store = proj.open();
        auto svc = proj.service();
        const auto head = svc.snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[1].pitch += 2;
        const auto reg = mcp::inAppRegistry();
        // Consent revoked by the person while the read tool runs.
        {
            Pipeline pipe;
            pipe.consent->grant(pipe.claudeConsent, ConsentScope::Session);
            pipe.claudeScript = {toolUse({{"call_1", "song_read", parse(R"({"include_score":false})")}}),
                                 toolUse({{"call_2", "song_propose", proposeInput(head.token.str(), changed, "after revoke")}}), endTurn("x")};
            mcp::RoleToolRun run;
            auto tools = mcp::buildRoleClientTools(reg, kRole, svc, run).value();
            for (auto& t : tools) {
                if (t.definition.name != "song_read") continue;
                auto inner = t.handler;
                t.handler = [inner, &pipe](const Json& in) {
                    auto out = inner(in);
                    pipe.consent->revoke(pipe.claudeConsent);  // the person withdraws consent mid-loop
                    return out;
                };
            }
            auto chain = pipe.claude(store, "gate-song");
            QVERIFY(chain.ok());
            auto loop = ws::runDurableToolLoop(store, proj.task, "consent-stop", *chain.value(), roleRequest(kClaudeModel), tools, loopOptions(), proj.ids);
            QVERIFY(loop.ok());
            QVERIFY(!loop.value().result.ok);
            QCOMPARE(loop.value().result.failure.kind, FailureKind::ConsentRequired);
            QCOMPARE(pipe.claudeCalls(), 1);
            QCOMPARE(run.calls, (std::vector<std::string>{"song.read"}));
            QVERIFY(run.proposals.empty());
            QVERIFY(loop.value().status == ws::LoopStatus::InProgress);  // nothing was sent: resumable after a new grant
            ++tally().refusals["consent"];
            tally().claudeExchanges += pipe.claudeCalls();
        }
        // A budget of two requests: the third turn is refused before the adapter.
        {
            QVERIFY(proj.openBudget("gate-budget", 2).empty());
            Pipeline pipe;
            pipe.qwenScript = {toolUse({{"call_1", "song_read", parse(R"({"include_score":false})")}}),
                               toolUse({{"call_2", "song_read", parse(R"({"include_score":true})")}}), endTurn("x")};
            mcp::RoleToolRun run;
            auto tools = mcp::buildRoleClientTools(reg, kRole, svc, run).value();
            auto chain = pipe.qwen(store, "gate-budget");
            QVERIFY(chain.ok());
            auto loop = ws::runDurableToolLoop(store, proj.task, "budget-stop", *chain.value(), roleRequest(kQwenModel), tools, loopOptions(), proj.ids);
            QVERIFY(loop.ok());
            QVERIFY(!loop.value().result.ok);
            QCOMPARE(QString::fromStdString(loop.value().result.failure.code), QStringLiteral("budget.persistent_refused"));
            QCOMPARE(pipe.qwenCalls(), 2);
            QCOMPARE(run.calls.size(), std::size_t{2});
            QCOMPARE(ws::ProviderBudgetLedger(store, proj.ids).usage("gate-budget").value().requests, std::int64_t{2});
            ++tally().refusals["budget"];
            tally().qwenExchanges += pipe.qwenCalls();
        }
        std::map<std::string, std::size_t> counts;
        const std::string before = fingerprint(store, proj.budgetLabels, &counts);
        proj.close();
        const std::string after = fingerprint(proj.open(), proj.budgetLabels);
        QCOMPARE(after, before);
        tally().identicalAfterReopen = tally().identicalAfterReopen && after == before;
        for (const auto& [k, v] : counts) tally().durable[k] += v;
        ++tally().slotsPassed;
    }

    // The report keeps network evidence (transport counters) apart from model evidence (all mocks) and records the
    // optional real smoke as pending the owner's approval.
    void gateReport() {
        const auto now = transportCounters();
        const auto& t = tally();
        Json net = Json::object();
        net["transport_attempts"] = static_cast<std::int64_t>(now.attempts - t.start.attempts);
        net["host_lookups"] = static_cast<std::int64_t>(now.hostLookups - t.start.hostLookups);
        net["network_objects"] = static_cast<std::int64_t>(now.networkObjects - t.start.networkObjects);
        Json ex = Json::array();
        for (const auto& [name, n] : std::vector<std::pair<std::string, int>>{{"claude-mock", t.claudeExchanges}, {"qwen-mock", t.qwenExchanges}}) {
            Json e = Json::object();
            e["provider"] = name;
            e["mock"] = true;
            e["count"] = n;
            ex.push(e);
        }
        Json model = Json::object();
        model["exchanges"] = ex;
        model["real_provider_calls"] = 0;
        Json refusals = Json::object();
        for (const auto& [k, v] : t.refusals) refusals[k] = v;
        Json durable = Json::object();
        for (const auto& [k, v] : t.durable) durable[k] = static_cast<std::int64_t>(v);
        durable["identical_after_reopen"] = t.identicalAfterReopen;
        Json report = Json::object();
        report["schema"] = "mg.provider.gate/1";
        report["network"] = net;
        report["model"] = model;
        report["refusals"] = refusals;
        report["durable"] = durable;
        report["slots_passed"] = t.slotsPassed;
        report["real_smoke"] = "owner_pending";
        std::printf("provider_gate_report: %s\n", report.dump().c_str());
        std::fflush(stdout);
        QCOMPARE(now.attempts, t.start.attempts);
        QCOMPARE(now.hostLookups, t.start.hostLookups);
        QCOMPARE(now.networkObjects, t.start.networkObjects);
        QVERIFY(t.identicalAfterReopen);
        QVERIFY(t.claudeExchanges > 0 && t.qwenExchanges > 0);
        QCOMPARE(t.slotsPassed, 7);
    }

private:
    // A curated tool loop through the factory chain: offered read + propose run once, the proposal is staged on a draft
    // branch, main is unchanged, one audit row per exchange lists the offered tools, one ledger row per send; an
    // unknown tool and more calls per turn than allowed run nothing.
    void curatedToolLoop(bool claude) {
        Project proj;
        const std::string err = proj.setup();
        QVERIFY2(err.empty(), err.c_str());
        auto& store = proj.open();
        auto svc = proj.service();
        const auto head = svc.snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch += 1;
        Pipeline pipe;
        if (claude) pipe.consent->grant(pipe.claudeConsent, ConsentScope::Session);
        std::vector<StructuredResponse> script = {toolUse({{"call_1", "song_read", parse(R"({"include_score":true})")}}),
                                                  toolUse({{"call_2", "song_propose", proposeInput(head.token.str(), changed, "raise the first bass note")}}),
                                                  endTurn("proposed one change")};
        (claude ? pipe.claudeScript : pipe.qwenScript) = script;
        const auto reg = mcp::inAppRegistry();
        mcp::RoleToolRun run;
        auto tools = mcp::buildRoleClientTools(reg, kRole, svc, run);
        QVERIFY(tools.ok());
        QVERIFY(tools.value().size() <= static_cast<std::size_t>(kMaxStrictTools));
        std::vector<std::string> offered;
        for (const auto& t : tools.value()) offered.push_back(t.definition.name);
        auto chain = claude ? pipe.claude(store, "gate-song") : pipe.qwen(store, "gate-song");
        QVERIFY(chain.ok());
        const char* model = claude ? kClaudeModel : kQwenModel;
        auto loop = ws::runDurableToolLoop(store, proj.task, claude ? "loop-claude" : "loop-qwen", *chain.value(), roleRequest(model), tools.value(),
                                           loopOptions(), proj.ids);
        QVERIFY(loop.ok());
        QVERIFY2(loop.value().result.ok, loop.value().result.failure.message.c_str());
        const int calls = claude ? pipe.claudeCalls() : pipe.qwenCalls();
        QCOMPARE(calls, 3);
        QCOMPARE(run.calls, (std::vector<std::string>{"song.read", "song.propose"}));
        QCOMPARE(run.proposals.size(), std::size_t{1});
        QVERIFY(run.proposals.front().candidateBranch != "main");
        QCOMPARE(svc.snapshot("main").value().token.str(), head.token.str());
        QCOMPARE(svc.snapshot(run.proposals.front().candidateBranch).value().branch.kind, ws::BranchKind::Draft);
        // Audited: one row per exchange, each listing exactly the offered tools; charged: one ledger row per send.
        auto rows = std::move(store.read()).take()->providerAuditForSession("gate-song").value();
        QCOMPARE(rows.size(), std::size_t{3});
        for (const auto& r : rows) {
            QVERIFY(r.mock);
            QCOMPARE(r.tools, offered);
        }
        QCOMPARE(ws::ProviderBudgetLedger(store, proj.ids).attempts("gate-song").value().size(), std::size_t{3});
        // Loop records hold no prompt or tool text.
        for (const auto& e : std::move(store.read()).take()->eventsFor(proj.task.str()).value()) {
            QVERIFY(e.payload.find("Tighten the bass") == std::string::npos);
            QVERIFY(e.payload.find("raise the first bass note") == std::string::npos);
        }
        (claude ? tally().claudeExchanges : tally().qwenExchanges) += calls;

        // An unknown tool and an over-long turn run nothing.
        Pipeline pipe2;
        if (claude) pipe2.consent->grant(pipe2.claudeConsent, ConsentScope::Session);
        (claude ? pipe2.claudeScript : pipe2.qwenScript) = decltype(pipe2.claudeScript){toolUse({{"call_7", "export_midi", parse("{}")}}), endTurn("x")};
        mcp::RoleToolRun run2;
        auto tools2 = mcp::buildRoleClientTools(reg, kRole, svc, run2).value();
        auto chain2 = claude ? pipe2.claude(store, "gate-song") : pipe2.qwen(store, "gate-song");
        QVERIFY(chain2.ok());
        auto unknown = ws::runDurableToolLoop(store, proj.task, claude ? "unknown-claude" : "unknown-qwen", *chain2.value(), roleRequest(model), tools2,
                                              loopOptions(), proj.ids);
        QVERIFY(unknown.ok());
        QVERIFY(!unknown.value().result.ok);
        QVERIFY(run2.calls.empty());
        ++tally().refusals["unknown_tool"];
        Pipeline pipe3;
        if (claude) pipe3.consent->grant(pipe3.claudeConsent, ConsentScope::Session);
        (claude ? pipe3.claudeScript : pipe3.qwenScript) = decltype(pipe3.claudeScript){
            toolUse({{"c1", "song_read", parse("{}")}, {"c2", "song_read", parse("{}")}, {"c3", "song_read", parse("{}")}}), endTurn("x")};
        mcp::RoleToolRun run3;
        auto tools3 = mcp::buildRoleClientTools(reg, kRole, svc, run3).value();
        auto chain3 = claude ? pipe3.claude(store, "gate-song") : pipe3.qwen(store, "gate-song");
        QVERIFY(chain3.ok());
        auto tooMany = ws::runDurableToolLoop(store, proj.task, claude ? "bound-claude" : "bound-qwen", *chain3.value(), roleRequest(model), tools3,
                                              loopOptions(), proj.ids);
        QVERIFY(tooMany.ok());
        QCOMPARE(QString::fromStdString(tooMany.value().result.failure.code), QStringLiteral("tool.too_many_calls"));
        QVERIFY(run3.calls.empty());
        ++tally().refusals["bounds"];
        (claude ? tally().claudeExchanges : tally().qwenExchanges) += claude ? pipe2.claudeCalls() + pipe3.claudeCalls() : pipe2.qwenCalls() + pipe3.qwenCalls();

        std::map<std::string, std::size_t> counts;
        const std::string before = fingerprint(store, proj.budgetLabels, &counts);
        proj.close();
        const std::string after = fingerprint(proj.open(), proj.budgetLabels);
        QCOMPARE(after, before);
        tally().identicalAfterReopen = tally().identicalAfterReopen && after == before;
        for (const auto& [k, v] : counts) tally().durable[k] += v;
        ++tally().slotsPassed;
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_integration_gate, TestProviderIntegrationGate)
#include "test_provider_integration_gate.moc"
