#include "document.h"

#include <QDir>
#include <QFileInfo>

#include "midigenesis/export/package.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#ifndef MIDIGENESIS_VERSION
#define MIDIGENESIS_VERSION "0.0.0"
#endif

namespace mg::gui {

// Owned in destruction-safe order: the bridge refers to the service, the service to the store; the lock outlives both.
struct StudioDocument::WorkspaceLink {
    std::unique_ptr<ws::ProjectLock> lock;  // null when opened read-only (another instance holds it)
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::optional<ws::WorkspaceService> service;
    std::optional<ws::DocumentBridge> bridge;
    ~WorkspaceLink() {
        bridge.reset();
        service.reset();
        store.reset();
        if (lock) lock->release();
    }
};

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

StudioDocument::StudioDocument(QObject* parent) : QObject(parent) {
    comp_.title = "Untitled";
    history_.push(comp_, "new");
}

StudioDocument::~StudioDocument() = default;

const Composition& StudioDocument::comp() const { return ws_ ? ws_->bridge->score() : comp_; }
bool StudioDocument::attached() const { return ws_ != nullptr; }
bool StudioDocument::workspaceReadOnly() const { return ws_ && ws_->bridge->readOnly(); }
ws::DocumentBridge* StudioDocument::bridge() { return ws_ ? &*ws_->bridge : nullptr; }
bool StudioDocument::canUndo() const { return ws_ ? ws_->bridge->canUndo() : history_.canUndo(); }
bool StudioDocument::canRedo() const { return ws_ ? ws_->bridge->canRedo() : history_.canRedo(); }
bool StudioDocument::dirty() const { return ws_ ? false : dirty_; }

QString StudioDocument::revisionToken() const {
    return ws_ ? qs(ws_->bridge->token()) : QStringLiteral("legacy-%1").arg(legacySeq_);
}

bool StudioDocument::fail(const QString& code, const QString& message, QString* error) {
    lastErrorCode_ = code;
    if (error) *error = message;
    return false;
}

void StudioDocument::ok() { lastErrorCode_.clear(); }

// Attached mode: one committed version through the bridge. A stale request refreshes the observed head (another writer
// committed) and is reported; nothing is merged.
bool StudioDocument::commitEdit(const Composition& next, const QString& label, QString* error) {
    auto r = ws_->bridge->edit(next, label.toStdString());
    if (!r.ok()) {
        const auto& e = r.error();
        if (e.code == "ws.bridge.noop") {  // nothing changed: not a failure, no version
            ok();
            return true;
        }
        if (e.code == "ws.service.stale" && ws_->bridge->refresh().ok()) emit changed();
        return fail(qs(e.code), qs(e.message), error);
    }
    ok();
    emit changed();
    return true;
}

bool StudioDocument::apply(const QString& label, const std::function<Status(Composition&)>& op, QString* error) {
    Composition next = comp();
    auto st = op(next);
    if (!st) return fail(qs(st.error().code), qs(st.error().message), error);
    if (ws_) return commitEdit(next, label, error);
    comp_ = std::move(next);
    history_.push(comp_, label.toStdString());
    dirty_ = true;
    ++legacySeq_;
    ok();
    emit changed();
    return true;
}

void StudioDocument::setComposition(const Composition& c, const QString& label) {
    if (ws_) {
        commitEdit(c, label, nullptr);
        return;
    }
    comp_ = c;
    history_.push(comp_, label.toStdString());
    dirty_ = true;
    ++legacySeq_;
    ok();
    emit changed();
}

bool StudioDocument::approve(const Composition& c, const QString& baseToken, const QString& label, QString* error) {
    if (ws_) {
        auto r = ws_->bridge->approve(c, baseToken.toStdString(), label.toStdString());
        if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
        ok();
        emit changed();
        return true;
    }
    if (baseToken != revisionToken())
        return fail(QStringLiteral("ws.service.stale"),
                    tr("The song changed since this result was prepared (%1, now %2); review it again.").arg(baseToken, revisionToken()),
                    error);
    setComposition(c, label);
    return true;
}

std::optional<gen::ComposeRequest> StudioDocument::composeRequest() const {
    const auto& c = comp();
    auto it = c.metadata.find("request");
    if (it == c.metadata.end()) return std::nullopt;
    auto j = Json::parse(it->second);
    if (!j || !j.value().isObject()) return std::nullopt;
    return exporter::requestFromJson(j.value());
}

void StudioDocument::undo() {
    if (ws_) {
        if (!ws_->bridge->canUndo()) return;
        auto r = ws_->bridge->undo();
        if (!r.ok()) {
            fail(qs(r.error().code), qs(r.error().message), nullptr);
            return;
        }
        ok();
        emit changed();
        return;
    }
    if (auto* c = history_.undo()) { comp_ = *c; dirty_ = true; ++legacySeq_; emit changed(); }
}

void StudioDocument::redo() {
    if (ws_) {
        if (!ws_->bridge->canRedo()) return;
        auto r = ws_->bridge->redo();
        if (!r.ok()) {
            fail(qs(r.error().code), qs(r.error().message), nullptr);
            return;
        }
        ok();
        emit changed();
        return;
    }
    if (auto* c = history_.redo()) { comp_ = *c; dirty_ = true; ++legacySeq_; emit changed(); }
}

Status StudioDocument::save(const QString& path) {
    if (ws_) return saveProject(path.toStdString(), comp());  // export of the head; the workspace stays the master
    auto st = saveProject(path.toStdString(), comp_);
    if (!st) return st;
    path_ = path;
    dirty_ = false;
    clearJournal();
    emit changed();
    return okStatus();
}

Status StudioDocument::load(const QString& path) {
    auto c = loadProject(path.toStdString());
    if (!c) return c.error();  // invalid/corrupt project: document untouched
    if (ws_) {  // import as one new version by the person; history is never replaced
        QString why;
        if (!commitEdit(c.value(), tr("Open project %1").arg(QFileInfo(path).fileName()), &why))
            return Status::fail(lastErrorCode_.toStdString(), why.toStdString());
        return okStatus();
    }
    comp_ = c.value();
    history_ = UndoHistory(200);
    history_.push(comp_, "open");
    path_ = path;
    dirty_ = false;
    ++legacySeq_;
    emit changed();
    return okStatus();
}

Status StudioDocument::autosave() {
    if (ws_) return okStatus();  // attached: every gesture is already committed
    if (journalPath_.isEmpty()) return Status::fail("doc.no_journal", "no journal path");
    return RecoveryJournal(journalPath_.toStdString()).append(comp_);
}

bool StudioDocument::hasRecovery() const { return !ws_ && !journalPath_.isEmpty() && QFileInfo::exists(journalPath_) && RecoveryJournal(journalPath_.toStdString()).recoverLatest().ok(); }

Status StudioDocument::recover() {
    auto c = RecoveryJournal(journalPath_.toStdString()).recoverLatest();
    if (!c) return c.error();
    setComposition(c.value(), "recovered from journal");
    return okStatus();
}

void StudioDocument::clearJournal() { if (!journalPath_.isEmpty()) RecoveryJournal(journalPath_.toStdString()).clear(); }

ws::WorkspaceService* StudioDocument::workspaceService() { return ws_ ? &*ws_->service : nullptr; }

bool StudioDocument::acceptWorkbenchPreview(const ws::WorkbenchPreview& preview, const QString& label, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    auto r = ws::acceptPreview(*ws_->bridge, preview, label.toStdString());
    if (!r.ok()) {
        if (r.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) emit changed();
        return fail(qs(r.error().code), qs(r.error().message), error);
    }
    ok();
    emit changed();
    return true;
}

bool StudioDocument::acceptStoredCandidate(const QString& revision, const QString& hash, const QString& baseToken, const QString& label,
                                           QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    auto id = ws::RevisionId::parse(revision.toStdString());
    if (!id.ok()) return fail(qs(id.error().code), qs(id.error().message), error);
    auto r = ws::acceptStoredCandidate(*ws_->bridge, id.value(), hash.toStdString(), baseToken.toStdString(), label.toStdString());
    if (!r.ok()) {
        if (r.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) emit changed();
        return fail(qs(r.error().code), qs(r.error().message), error);
    }
    ok();
    emit changed();
    return true;
}

StudioDocument::PlanStatus StudioDocument::planStatus() const {
    PlanStatus s;
    if (ws_) {
        const auto v = ws::planViewOf(ws_->bridge->head().envelope);
        s.state = qs(std::string(ws::planStateName(v.state)));
        s.planText = qs(v.planText);
        s.detachReason = qs(v.detachReason);
        return s;
    }
    if (auto it = comp_.metadata.find(ws::kPlanMirrorKey); it != comp_.metadata.end()) {
        s.state = QStringLiteral("legacy");
        s.planText = qs(it->second);
    }
    return s;
}

bool StudioDocument::commitPlan(const QString& source, std::uint64_t seed, const QString& baseToken, const QString& label, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    ws::CompileRequest req{source.toStdString(), seed, baseToken.toStdString(), label.toStdString()};
    auto r = ws::compilePlan(*ws_->bridge, req);
    if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
    ok();
    emit changed();
    return true;
}

Status StudioDocument::saveDraft(const QString& key, const QString& text) {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "drafts are kept only in a song workspace");
    auto r = ws::saveDraft(*ws_->service, ws_->bridge->branch(), key.toStdString(), text.toStdString());
    if (!r.ok()) return r.error();
    return okStatus();
}

std::optional<QString> StudioDocument::draft(const QString& key) const {
    if (!ws_) return std::nullopt;
    auto b = ws::latestDrafts(*ws_->service, ws_->bridge->branch());
    if (!b.ok()) return std::nullopt;
    auto d = b->get(key.toStdString());
    if (!d) return std::nullopt;
    return qs(*d);
}

Status StudioDocument::attachWorkspace(const QString& dir, const QString& title) {
    if (ws_) return Status::fail("doc.ws.attached", "a workspace is already attached");
    if (!QDir().mkpath(dir)) return Status::fail("ws.lock.dir", "the workspace folder cannot be created");
    const std::string d = QDir(dir).absolutePath().toStdString();
    auto link = std::make_unique<WorkspaceLink>();
    auto attempt = ws::ProjectLock::tryAcquire(d, MIDIGENESIS_VERSION);
    if (!attempt.ok()) return attempt.error();
    link->lock = std::move(attempt.value().lock);
    ws::SqliteOptions opt;
    opt.readOnly = link->lock == nullptr;  // another instance holds the project: read-only second opener (MG-325)
    auto store = ws::SqliteWorkspaceStore::open((QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString(), opt);
    if (!store.ok()) return store.error();
    link->store = std::move(store).take();
    auto svc = ws::WorkspaceService::open(*link->store);
    if (!svc.ok() && svc.error().code == "ws.service.no_workspace" && !opt.readOnly)
        svc = ws::WorkspaceService::create(*link->store, title.toStdString());
    if (!svc.ok()) return svc.error();
    link->service.emplace(std::move(svc).take());
    auto bridge = ws::DocumentBridge::attach(*link->service);
    if (!bridge.ok()) return bridge.error();
    link->bridge.emplace(std::move(bridge).take());
    ws_ = std::move(link);
    path_.clear();
    dirty_ = false;
    ok();
    emit changed();
    return okStatus();
}

}  // namespace mg::gui
