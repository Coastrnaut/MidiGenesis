#pragma once
// Fault-injection song and provider pipeline (MG-558, reused by MG-559..MG-562). Test-only; offline.
// - createCrashSong: a real SQLite song folder (<folder>/workspace.sqlite, the studio's file name) holding a seeded song
//   (Bass track with one locked note, a locked Pad track), a plain guided session with one bass_specialist task on the
//   Claude-like provider profile and an open provider budget "crash-song".
// - CrashPipeline: the MG-482 provider factory with a scripted Claude-like adapter installed through the factory's
//   adapter seam. The adapter is a LABELLED MOCK: it appends one line per call to <folder>/transport.log (opened, written,
//   closed) before answering - that log is the oracle for "a request reached the transport". Hooks let a helper process
//   stop at an exact point before or after the line. Consent is granted in a consent file inside the song folder (never
//   the user's settings). Every chain carries the MG-494/MG-485/MG-490/MG-493 workspace bindings like the MG-496 gate.
// No real provider, endpoint or credential is involved anywhere.
#include <QFile>
#include <QString>

#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::fault {

inline constexpr const char* kProfile = "pp_c1a0de00c1a0de00";
inline constexpr const char* kModel = "claude-opus-5-5";
inline constexpr const char* kRole = "bass_specialist";
inline constexpr const char* kBudget = "crash-song";
inline constexpr Tick kBar = 1920;

inline std::string dbPath(const std::string& folder) { return folder + "/" + ws::kDatabaseFileName; }
inline std::string transportLogPath(const std::string& folder) { return folder + "/transport.log"; }

// Number of transport attempts recorded so far (0 when the log does not exist).
inline int transportAttempts(const std::string& folder) {
    QFile f(QString::fromStdString(transportLogPath(folder)));
    if (!f.open(QIODevice::ReadOnly)) return 0;
    return static_cast<int>(f.readAll().count('\n'));
}

inline Composition crashSeedSong(int bassOffset = 0) {
    Composition c;
    c.title = "Crash";
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}};
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    for (int b = 0; b < 4; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = kBar / 2;
        n.pitch = 40 + b + bassOffset;
        n.locked = b == 0;  // one locked note
        bass.notes.push_back(n);
    }
    c.tracks.push_back(bass);
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.locked = true;  // a locked track
    for (int b = 0; b < 4; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = kBar;
        n.pitch = 60 + (b % 3);
        pad.notes.push_back(n);
    }
    c.tracks.push_back(pad);
    return c;
}

struct CrashSong {
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    ws::SessionId session;
    ws::TaskId task;
};

inline Result<CrashSong> createCrashSong(const std::string& folder) {
    CrashSong out;
    auto store = ws::SqliteWorkspaceStore::open(dbPath(folder));
    if (!store.ok()) return store.error();
    out.store = std::move(store).take();
    auto svc = ws::WorkspaceService::create(*out.store, "Crash song");
    if (!svc.ok()) return svc.error();
    auto person = ws::DocumentBridge::attach(svc.value());
    if (!person.ok()) return person.error();
    if (auto e = person->edit(crashSeedSong(), "seed"); !e.ok()) return e.error();
    auto head = svc->snapshot("main");
    if (!head.ok()) return head.error();
    ws::IdGenerator& ids = ws::processIdGenerator();
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Active, t, t};
    ws::TaskRecord task;
    task.id = ids.next<ws::IdKind::Task>().value();
    task.session = s.id;
    task.role = kRole;
    task.baseRevision = head->revision.id;
    task.providerProfile = kProfile;
    task.status = ws::TaskStatus::Running;
    task.createdAt = task.updatedAt = t;
    {
        auto tx = out.store->write();
        if (!tx.ok()) return tx.error();
        if (auto r = tx.value()->insertSession(s); !r.ok()) return r.error();
        if (auto r = tx.value()->insertTask(task); !r.ok()) return r.error();
        if (auto r = tx.value()->commit(); !r.ok()) return r.error();
    }
    out.session = s.id;
    out.task = task.id;
    ws::BudgetLimitValues lim;
    lim.maxCostMicros = 50'000'000;
    if (auto b = ws::ProviderBudgetLedger(*out.store).openSession(kBudget, lim); !b.ok()) return b.error();
    return out;
}

inline ai::PriceTable crashPrices() {
    ai::PriceTable p;
    ai::ModelPrice m;
    m.model = kModel;
    m.inputPerMTok = 5.0;  // test prices, not a statement about any real tariff
    m.outputPerMTok = 25.0;
    (void)p.set(m);
    return p;
}

inline ai::StructuredResponse scriptedAnswer() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "{\"bass\":\"tightened\"}";
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {120, 40, 0, 0, true};
    r.model = kModel;
    return r;
}

inline ai::StructuredRequest roleRequest() {
    ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = kModel;
    r.system = "You are the bass specialist.";
    r.turns = {{"user", "Tighten the bass line of the verse.", {}, {}}};
    r.maxTokens = 512;
    return r;
}
inline std::string requestDigest(const ai::StructuredRequest& r) { return sha256Hex(r.system + "\n" + r.turns.front().text); }

// Hooks of the scripted transport: called immediately before / after the attempt line is written.
struct TransportHooks {
    std::function<void()> beforeLine;
    std::function<void()> afterLine;
};

// LABELLED MOCK adapter (isMock() == true): logs every call, then answers from its script.
class LoggingScriptedAdapter : public ai::ModelProvider {
public:
    LoggingScriptedAdapter(std::string folder, std::shared_ptr<TransportHooks> hooks)
        : folder_(std::move(folder)), hooks_(std::move(hooks)), inner_("claude-mock", ai::claudeCapabilities(), {scriptedAnswer()}) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (hooks_ && hooks_->beforeLine) hooks_->beforeLine();
        {
            std::ofstream log(transportLogPath(folder_), std::ios::app);
            log << "attempt " << requestDigest(req).substr(0, 16) << "\n";
        }
        if (hooks_ && hooks_->afterLine) hooks_->afterLine();
        return inner_.send(req);
    }
    void cancel() override { inner_.cancel(); }

private:
    std::string folder_;
    std::shared_ptr<TransportHooks> hooks_;
    ai::ScriptedModelProvider inner_;
};

class CrashPipeline {
public:
    explicit CrashPipeline(std::string folder) : folder_(std::move(folder)), hooks_(std::make_shared<TransportHooks>()) {
        consent_ = std::make_unique<qt::ConsentStore>(QString::fromStdString(folder_ + "/consent.ini"));
        request_.providerName = QStringLiteral("claude@api.anthropic.com");
        request_.destination = QStringLiteral("https://api.anthropic.com:443");
        request_.dataCategories = qt::defaultDataCategories();
        request_.model = QString::fromLatin1(kModel);
        request_.maxOutputTokensPerRequest = 4096;
        consent_->grant(request_, qt::ConsentScope::Session);
        factory_.setAdapterBuilder([this](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<LoggingScriptedAdapter>(folder_, hooks_);
        });
    }
    TransportHooks& hooks() { return *hooks_; }

    Result<std::unique_ptr<qt::ProviderChain>> claude(ws::WorkspaceStore& store) {
        qt::ProviderChainOptions o;
        o.entry = qt::ProviderEntryPoint::ComposerSession;
        qt::ClaudeConfig c;
        c.model = QString::fromLatin1(kModel);
        c.maxTokens = 512;
        o.claude = c;
        o.consentStore = consent_.get();
        o.consentRequest = request_;
        o.retryOwner = qt::RetryOwner::DurablePolicy;
        o.prices = crashPrices();
        o.persistentBudget = qt::ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(store), kBudget, kRole, kProfile};
        o.persistentAudit = qt::ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(store), kBudget, kRole, kProfile};
        o.failoverPolicy = qt::ProviderChainOptions::FailoverPolicy{std::make_shared<ws::DirectPausePort>(store)};
        return factory_.build(std::move(o));
    }

private:
    std::string folder_;
    std::shared_ptr<TransportHooks> hooks_;
    std::unique_ptr<qt::ConsentStore> consent_;
    qt::ConsentRequest request_;
    qt::ProviderFactory factory_;
};

}  // namespace mg::fault
