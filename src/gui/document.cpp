#include "document.h"

#include <QCoreApplication>
#include <QDir>
#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QScopedValueRollback>
#include <QTimer>
#include <algorithm>
#include <chrono>
#include <future>
#include <map>
#include <utility>
#include <atomic>
#include <mutex>
#include <thread>

#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/export/package.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/recovery_take.h"
#include "midigenesis/timeline/selection_carry.h"
#include "midigenesis/workspace/archive_estimate.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/journal_maintenance.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/shutdown.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/writer_queue.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#ifndef MIDIGENESIS_VERSION
#define MIDIGENESIS_VERSION "0.0.0"
#endif

namespace mg::gui {

namespace {
// MG-1562: one number for the title, the tracks and the notes of a version, independent of the order of the notes.
std::uint64_t versionKey(const Composition& c) {
    const auto mix = [](std::uint64_t h, std::uint64_t v) {
        h = (h ^ v) * 0x9E3779B97F4A7C15ull;
        return h ^ (h >> 29);
    };
    std::uint64_t key = mix(1, c.tracks.size());
    for (const char ch : c.title) key = mix(key, static_cast<unsigned char>(ch));
    for (const Track& t : c.tracks) {
        std::uint64_t notes = 0;
        for (const Note& n : t.notes) {
            std::uint64_t one = mix(mix(2, static_cast<std::uint64_t>(n.id)), static_cast<std::uint64_t>(n.start));
            one = mix(one, static_cast<std::uint64_t>(n.duration));
            notes += mix(one, static_cast<std::uint64_t>(n.pitch * 256 + n.velocity));
        }
        key = mix(mix(key, static_cast<std::uint64_t>(t.id)), notes);
    }
    return key;
}
}  // namespace

// Owned in destruction-safe order: the bridge refers to the service, the service to the store; the lock outlives both.
struct StudioDocument::WorkspaceLink {
    const std::uint64_t number = [] {  // see openedSongNumber
        static std::atomic<std::uint64_t> last{0};
        return ++last;
    }();
    // MG-547: the workspace writer thread with its own connection; stores completed edits off the UI thread (debounce
    // > 0). Null for a read-only or non-durable workspace or when it could not start (then stores stay synchronous).
    std::unique_ptr<ws::WriterQueue> writer;
    std::optional<std::future<Result<ws::StoredEdit>>> inflight;  // the store in flight
    std::uint64_t storeTicket = 0;
    std::unique_ptr<ws::ProjectLock> lock;  // null when opened read-only (another instance holds it)
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::string dbPath;  // MG-611: the database file, for stores opened on other threads (one store per thread)
    bool leaveFolderAsItIs = false;  // MG-2278 (FR-002): a declined recovery; no read-only open leaves helper files in the folder
    std::optional<ws::WorkspaceService> service;
    std::optional<ws::DocumentBridge> bridge;
    std::optional<ws::RevisionId> mainSeen;    // MG-5308: while another branch is shown
    ws::DraftReopenReport reopenedDraft;       // MG-1638
    // MG-1835, by branch id: when the automatic save was last confirmed, and what the service itself had stored by then (the
    // writer thread stores through a service of its own). See lastSavedAtMs().
    struct ConfirmedSave {
        qint64 atMs = 0;
        std::optional<ws::RevisionId> serviceStored;
    };
    std::map<std::string, ConfirmedSave> confirmedSaves;
    ws::SaveTracker tracker;                   // MG-337/MG-342 save status of this document
    std::optional<ws::EditAutosave> autosave;  // MG-342: refers to bridge and tracker
    std::optional<ws::CheckpointScheduler> checkpoints;  // MG-343: refers to service and tracker
    ws::RestoredTexts restored;                          // MG-5220: about the drafts that `checkpoints` was opened with
    std::vector<ws::UnreadableDraftNote> unreadable;     // MG-4743
    std::optional<Error> unchecked;                      // MG-4743: the look at the typed text failed; nothing of it is shown
    std::unique_ptr<ws::JournalMaintainer> journal;      // MG-344: own thread and connection; never the studio's
    std::optional<ws::BackupScheduler> backups;          // MG-348: refers to store
    QString dir;                                         // absolute workspace folder
    ~WorkspaceLink() {
        if (writer) writer->stop();  // MG-547: a store in flight finishes (durably) before anything closes
        writer.reset();
        journal.reset();  // joins the maintenance thread (closes its connection there) before anything else
        backups.reset();
        checkpoints.reset();
        autosave.reset();
        bridge.reset();
        service.reset();
        store.reset();
        if (lock) lock->release();
    }
};

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

struct StudioDocument::ClassicMarks {
    std::mutex mutex;
    PrivateMarks marks;
};

// MG-4749: from before another song can be shown until every observer knows it.
struct StudioDocument::ShowsSong {
    explicit ShowsSong(StudioDocument& d) : mark(*d.shownMark_) {
        ++mark.underWay;
        ++mark.change;
    }
    ~ShowsSong() { --mark.underWay; }
    ShowsSong(const ShowsSong&) = delete;
    ShowsSong& operator=(const ShowsSong&) = delete;
    ShownMark& mark;
};

StudioDocument::StudioDocument(QObject* parent) : QObject(parent) {
    comp_.title = "Untitled";
    rememberMarks();
    history_.setByteCap(budget_.undoHistoryBytes);  // MG-548
    history_.push(comp_, "new");
    clock_.start();
    saveTimer_ = new QTimer(this);
    saveTimer_->setSingleShot(true);
    connect(saveTimer_, &QTimer::timeout, this, &StudioDocument::onSaveTimer);
    connect(this, &StudioDocument::changed, this, [this] {
        ++displaySeq_;
        ++shownMark_->change;
        if (!previewing()) {
            const auto key = versionKey(comp());
            const bool again = std::exchange(readAgain_, false);
            songOf_.try_emplace(key, song_);
            const auto [it, unseen] = numberOf_.try_emplace(key, again ? songs_ + 1 : number_);
            if (unseen && again) unsure_.insert(++songs_);
            number_ = it->second;
            markTracks(key, again || loadingSong_);
        }
        followImportMark();  // MG-4036
    });
    songOf_[versionKey(comp_)] = numberOf_[versionKey(comp_)] = song_;
    keepTimer_ = new QTimer(this);  // MG-4370
    keepTimer_->setSingleShot(true);
    keepTimer_->setInterval(250);
    connect(keepTimer_, &QTimer::timeout, this, [this] { (void)keepUnsavedEdits(); });
    connect(this, &StudioDocument::saveStateChanged, this, &StudioDocument::followUnsavedEdits);
    checkpointTimer_ = new QTimer(this);
    checkpointTimer_->setInterval(1000);
    connect(checkpointTimer_, &QTimer::timeout, this, &StudioDocument::onCheckpointTimer);
    journalTimer_ = new QTimer(this);
    journalTimer_->setInterval(static_cast<int>(ws::kDefaultMaintenanceIntervalMs));
    connect(journalTimer_, &QTimer::timeout, this, [this] {
        if (auto r = journalReport(); r && r->journalLarge) emit journalLarge(r->walBytesAfter);
        requestJournalMaintenance();
    });
}

// MG-547: the writer is stopped (a store in flight completes durably) while this object is still whole; its answer is
// not applied any more.
StudioDocument::~StudioDocument() {
    if (ws_ && ws_->writer) ws_->writer->stop();
    saveNote_->follow(nullptr, false);
}

const Composition& StudioDocument::comp() const { return ws_ ? ws_->autosave->shown() : comp_; }
bool StudioDocument::attached() const { return ws_ != nullptr; }
bool StudioDocument::workspaceReadOnly() const { return ws_ && ws_->bridge->readOnly(); }
ws::DocumentBridge* StudioDocument::bridge() { return ws_ ? &*ws_->bridge : nullptr; }
bool StudioDocument::canUndo() const { return ws_ ? (ws_->autosave->hasPending() || ws_->bridge->canUndo()) : history_.canUndo(); }  // pending edits are stored by undo() first
bool StudioDocument::canRedo() const { return ws_ ? ws_->bridge->canRedo() : history_.canRedo(); }
bool StudioDocument::dirty() const { return ws_ ? ws_->autosave->hasPending() : dirty_; }

// MG-342: reading the token stores any pending edit first, so the token names the version that is shown. When that
// store fails the stored head's token is returned and work prepared against it is refused as stale later.
QString StudioDocument::revisionToken() const {
    if (!ws_) return QStringLiteral("legacy-%1").arg(legacySeq_);
    // MG-4132: kept edits (their save was refused) are not tried again by a mere read.
    if (ws_->autosave->hasPending() && !ws_->autosave->keptAfterRefusal()) (void)const_cast<StudioDocument*>(this)->flushKeeping(nullptr);
    return qs(ws_->bridge->token());
}

QString StudioDocument::displayToken() const {
    const QString committed = committedRevisionToken();  // MG-406: one source for both non-flushing reads
    return ws_ && ws_->autosave->hasPending() ? committed + QStringLiteral("+pending-%1").arg(displaySeq_) : committed;
}

QString StudioDocument::committedRevisionToken() const {
    if (!ws_) return QStringLiteral("legacy-%1").arg(legacySeq_);
    return qs(ws_->bridge->token());
}

bool StudioDocument::fail(const QString& code, const QString& message, QString* error) {
    lastErrorCode_ = code;
    if (error) *error = message;
    return false;
}

void StudioDocument::ok() { lastErrorCode_.clear(); }

// Attached mode: one committed version through the bridge. A stale request refreshes the observed head (another writer
// committed) and is reported; nothing is merged.
// MG-342: the completed gesture goes through the autosave scheduler; with debounce 0 it is stored at once (MG-327).
namespace {
// MG-4036: marks the changes made inside it as edits of the song shown (see StudioDocument::editing_).
struct EditScope {
    explicit EditScope(bool& flag) : flag_(flag), old_(flag) { flag_ = true; }
    ~EditScope() { flag_ = old_; }
    EditScope(const EditScope&) = delete;
    EditScope& operator=(const EditScope&) = delete;

private:
    bool& flag_;
    bool old_;
};
}  // namespace

bool StudioDocument::commitEdit(const Composition& next, const QString& label, QString* error) {
    if (auto refusal = damageRefusal()) return fail(qs(refusal->code), qs(refusal->message), error);  // MG-4049
    const ShowsSong shows(*this);  // MG-4740: an edit can change the locks
    keptAtSessionEnd_ = false;  // MG-4370: the session goes on
    auto r = ws_->autosave->completed(next, label.toStdString(), clock_.elapsed());
    emit saveStateChanged();
    switch (r.outcome) {
        case ws::FlushOutcome::Nothing:  // pending: shown now, stored after the debounce (MG-547: on the writer thread)
            ok();
            emit changed();
            pumpStore();
            armSaveTimer();
            return true;
        case ws::FlushOutcome::NoChange:  // nothing changed: not a failure, no version
            ok();
            return true;
        case ws::FlushOutcome::Committed:
            ok();
            emit changed();
            return true;
        case ws::FlushOutcome::Refused:
        case ws::FlushOutcome::Failed:
            break;
    }
    const Error e = r.error ? *r.error : Error{"ws.autosave.flush", "the edit was not stored"};
    const bool wasEditing = editing_;
    editing_ = wasEditing && ws_->autosave->kept();  // MG-4036: unless the edit is kept (MG-4132), the version shown now is not this edit
    if (e.code == "ws.service.stale" && !ws_->autosave->hasPending()) ws_->bridge->refresh();
    tellChanged();
    // The caller tells its own edit; others waited beside it after a failed save. A folder open for reading only refuses at
    // once, where another folder does after the delay: MG-3934 tells both in the same way.
    if (r.takenBack.size() > 1 || e.code == "ws.service.read_only") tellTakenBack(r);
    editing_ = wasEditing;
    return fail(qs(e.code), ws_->autosave->kept() ? notSavedWords(qs(e.message)) : qs(e.message), error);
}

// MG-4132 FR-007: the label is read after the attempt, so it names every edit that is still unsaved, also one that was
// on its way to the store.
QString StudioDocument::notSavedWords(const QString& why) const {
    const QString words = tr("Your latest edits (%1) were not saved: %2. They are still in the window.")
                              .arg(qs(ws_->autosave->pendingLabel()), why.isEmpty() ? tr("the save did not finish") : why);
    if (!ws_->autosave->kept()) return words;
    return words + QLatin1Char(' ') +
           (ws_->autosave->keptAfterRefusal() ? tr("Undo takes them out; Edit > Save Recovery Copy keeps them in a file.")
                                              : tr("Edit > Retry save tries again; Edit > Save Recovery Copy keeps them in a file."));
}

bool StudioDocument::flushKeeping(QString* error) {
    if (!ws_ || !ws_->autosave->hasPending()) return true;
    const bool was = ws_->autosave->keepOnRefusal();
    ws_->autosave->setKeepOnRefusal(true);
    QString why;
    const bool stored = flushPending(&why);
    ws_->autosave->setKeepOnRefusal(was);
    if (!stored && error) *error = notSavedWords(why);
    return stored;
}

void StudioDocument::tellTakenBack(const ws::FlushResult& refused) {
    if (const std::string text = ws::takenBackText(refused); !text.empty()) emit editsTakenBack(qs(text));
}

bool StudioDocument::flushPending(QString* error) {
    if (!ws_ || !ws_->autosave->hasPending()) return true;
    saveTimer_->stop();
    if (ws_->inflight) {
        // MG-547: an action that needs the stored head (undo, approval, export, token, close) waits for the store in
        // flight on the writer thread; the person asked for that action and waits for it anyway. The rest is stored
        // below on this thread, as before.
        auto r = settleStore(true);
        if (r.outcome == ws::FlushOutcome::Refused || r.outcome == ws::FlushOutcome::Failed) {
            const Error e = r.error ? *r.error : Error{"ws.autosave.flush", "pending edits were not stored"};
            armSaveTimer();  // MG-4265: edits made meanwhile are still pending and are stored next
            return fail(qs(e.code), qs(e.message), error);
        }
        if (!ws_->autosave->hasPending()) return true;
    }
    auto r = ws_->autosave->flush();
    emit saveStateChanged();
    if (r.outcome == ws::FlushOutcome::Committed || r.outcome == ws::FlushOutcome::NoChange) {
        if (r.shownReplaced) tellStored();  // observers re-read the stored head
        return true;
    }
    const Error e = r.error ? *r.error : Error{"ws.autosave.flush", "pending edits were not stored"};
    // MG-4132: a refusal kept before an action leaves the edits pending on their own version: the head is not re-read
    // under them.
    if (e.code == "ws.service.stale" && !ws_->autosave->hasPending()) ws_->bridge->refresh();
    tellChanged();
    tellTakenBack(r);
    return fail(qs(e.code), qs(e.message), error);
}

// ---- MG-547 asynchronous store (fix of the MG-545 drag-release measurement) ----

void StudioDocument::pumpStore() {
    if (!ws_ || !ws_->writer || ws_->inflight || !ws_->autosave->asyncStore() || putOffDueSave()) return;
    if (auto job = ws_->autosave->takeDue(clock_.elapsed())) startStore(std::move(*job));
}

void StudioDocument::startStore(ws::AsyncStoreJob job) {
    const std::uint64_t ticket = job.ticket;
    ws_->storeTicket = ticket;
    // The writer thread runs the store against its own connection; its answer is applied on this (UI) thread.
    ws_->inflight = ws_->writer->submit<ws::StoredEdit>([this, job = std::move(job)](ws::WorkspaceService& service) {
        auto r = ws::storeEdit(service, job);
        QMetaObject::invokeMethod(this, [this, t = job.ticket] { onStoreFinished(t); }, Qt::QueuedConnection);
        return r;
    });
    emit saveStateChanged();  // "Saving..."
}

void StudioDocument::onStoreFinished(std::uint64_t ticket) {
    if (!ws_ || !ws_->inflight || ticket != ws_->storeTicket) return;  // already applied (an action waited for it)
    (void)settleStore(false);
    pumpStore();  // edits completed meanwhile may already be due
    armSaveTimer();
}

ws::FlushResult StudioDocument::settleStore(bool fromFlush) {
    ws::FlushResult r;
    if (!ws_ || !ws_->inflight) return r;
    auto result = ws_->inflight->get();  // ready (or ready within microseconds) unless an action waits on purpose
    ws_->inflight.reset();
    r = ws_->autosave->finishAsync(ws_->storeTicket, std::move(result));
    emit saveStateChanged();
    if (r.outcome == ws::FlushOutcome::Committed || r.outcome == ws::FlushOutcome::NoChange) {
        if (!fromFlush) ok();
    } else if (r.error) {
        lastErrorCode_ = qs(r.error->code);
    }
    if (r.shownReplaced) tellStored();
    tellTakenBack(r);
    return r;
}

void StudioDocument::armSaveTimer() {
    if (!ws_) return;
    auto d = ws_->autosave->deadline();
    if (!d) {
        saveTimer_->stop();
        return;
    }
    const bool putOff = closing_ && clock_.elapsed() < askHeldAgainAt_;  // MG-5402: a due save looks again after a second
    const qint64 wait = std::max<qint64>(putOff ? 1000 : 0, *d - clock_.elapsed());
    saveTimer_->start(static_cast<int>(std::min<qint64>(wait, ws::kMaxAutosaveMaxDelayMs)));
}

// A coarse timer may wake early (Qt CoarseTimer, up to 5% of the interval): tick() stores only when due, else re-arm.
void StudioDocument::onSaveTimer() {
    if (!ws_) return;
    if (ws_->autosave->asyncStore()) {  // MG-547: hand the due copy to the writer thread; never store here
        pumpStore();
        if (!ws_->inflight) armSaveTimer();
        return;
    }
    if (putOffDueSave()) return armSaveTimer();  // MG-5402
    auto r = ws_->autosave->tick(clock_.elapsed());
    if (r.outcome == ws::FlushOutcome::Nothing) {
        armSaveTimer();
        return;
    }
    emit saveStateChanged();
    if (r.outcome == ws::FlushOutcome::Committed || r.outcome == ws::FlushOutcome::NoChange) {
        ok();
        if (r.shownReplaced) tellStored();  // observers re-read the stored head (no reference to a freed copy)
        return;
    }
    if (r.error) {
        if (r.error->code == "ws.service.stale" && !ws_->autosave->hasPending()) ws_->bridge->refresh();
        lastErrorCode_ = qs(r.error->code);
    }
    tellChanged();
    tellTakenBack(r);
}

Status StudioDocument::setAutosaveOptions(const ws::AutosaveOptions& options) {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "autosave applies to a song workspace");
    if (auto st = ws::validateAutosaveOptions(options); !st) return st;
    if (!flushKeeping(nullptr)) return Status::fail(lastErrorCode_.toStdString(), "pending edits could not be stored");
    auto a = ws::EditAutosave::create(*ws_->bridge, ws_->tracker, options);
    if (!a.ok()) return a.error();
    ws_->autosave.reset();
    ws_->autosave.emplace(std::move(a).take());
    ws_->autosave->setAsyncStore(offThreadAllowed_ && ws_->writer && options.debounceMs > 0);  // MG-547
    ws_->autosave->setClock(saveClock(*ws_));  // MG-1835
    return okStatus();
}

void StudioDocument::setOffThreadStoreAllowed(bool allowed) {
    offThreadAllowed_ = allowed;
    if (!ws_) return;
    if (ws_->inflight) (void)settleStore(true);
    ws_->autosave->setAsyncStore(allowed && ws_->writer && ws_->autosave->options().debounceMs > 0);
}

Status StudioDocument::setMemoryBudget(const MemoryBudget& budget) {
    if (auto st = validateMemoryBudget(budget); !st) return st;
    budget_ = budget;
    history_.setByteCap(budget_.undoHistoryBytes);
    return okStatus();
}

QString StudioDocument::memoryNotice() const {
    if (ws_ || history_.droppedForMemory() == 0) return {};
    return qs(describeHistoryLimit(history_.size() > 0 ? history_.size() - 1 : 0, history_.droppedForMemory(), budget_.undoHistoryBytes));
}

bool StudioDocument::storesOffUiThread() const { return ws_ && ws_->autosave->asyncStore(); }
bool StudioDocument::storeInFlight() const { return ws_ && ws_->inflight.has_value(); }

bool StudioDocument::hasPendingEdits() const { return ws_ && ws_->autosave->hasPending(); }
bool StudioDocument::flushAutosave(QString* error) { return flushKeeping(error); }

QString StudioDocument::storePendingEdits() {
    if (!attached()) return {};
    if (!ws_->autosave->hasPending()) return {};
    // MG-4132 FR-007: the action runs only when the pending edits were stored. A refused or failed save stops it, says
    // what was not saved, and keeps the edits pending and shown in the window (keep mode: nothing is thrown away and no
    // newer version is read under them, so no later save writes them over another writer's version).
    QString why;
    if (!flushKeeping(&why)) return why;
    return displayToken() == committedRevisionToken() ? QString() : tr("Your latest edits could not be saved yet; save them first.");
}

bool StudioDocument::retrySave(QString* error) {
    if (!ws_) return true;
    saveTimer_->stop();
    if (!flushKeeping(error)) return false;  // the store in flight answers first (MG-547)
    ok();
    emit saveStateChanged();
    return true;
}

ws::SaveBadge StudioDocument::saveBadge() const {
    if (ws_) return ws::saveBadge(ws_->tracker.view());
    ws::SaveBadge b;  // legacy: never names a stored version
    b.state = dirty_ ? ws::BadgeState::Pending : ws::BadgeState::Clean;
    b.text = dirty_ ? "Unsaved changes" : "No unsaved changes";
    return b;
}

namespace {
std::function<qint64()>& wallClockForTest() {
    static std::function<qint64()> now;
    return now;
}
}  // namespace
void StudioDocument::setWallClockForTest(std::function<qint64()> now) { wallClockForTest() = std::move(now); }

// Read by the autosave at each confirmed save and at no other time (EditAutosave::setClock). The wall clock is noted here:
// taken later from the monotonic clock it would be wrong after the computer slept.
std::function<std::int64_t()> StudioDocument::saveClock(WorkspaceLink& link) {
    return [this, &link] {
        const auto& test = wallClockForTest();
        const ws::BranchId& branch = link.bridge->branchId();
        const auto stored = link.service->lastStoredHere(branch);
        WorkspaceLink::ConfirmedSave save{test ? test() : QDateTime::currentMSecsSinceEpoch(), {}};
        if (stored) save.serviceStored = stored->revision;
        link.confirmedSaves.insert_or_assign(branch.str(), save);
        return std::int64_t(clock_.elapsed());
    };
}

std::optional<qint64> StudioDocument::lastSavedAtMs() const {
    if (!ws_) return std::nullopt;
    const ws::BranchId& branch = ws_->bridge->branchId();
    const auto stored = ws_->service->lastStoredHere(branch);
    if (const auto it = ws_->confirmedSaves.find(branch.str()); it != ws_->confirmedSaves.end())
        if (!stored || it->second.serviceStored == stored->revision) return it->second.atMs;  // nothing past the automatic save since
    return stored ? std::optional<qint64>(stored->at.ms) : std::nullopt;
}

bool StudioDocument::savedSinceOpening() const { return ws_ && (!ws_->confirmedSaves.empty() || ws_->service->storedAnythingHere()); }

ws::SaveView StudioDocument::saveView() const { return ws_ ? ws_->tracker.view() : ws::SaveView{}; }

bool StudioDocument::criticalPersistenceAvailable() const { return !ws_ || ws_->tracker.criticalPersistenceAvailable(); }

void StudioDocument::SaveNote::follow(const ws::SaveTracker* tracker, bool readOnly) {
    std::lock_guard lock(mutex_);
    tracker_ = tracker;
    readOnly_ = readOnly;
}

StudioDocument::SaveNote::Now StudioDocument::SaveNote::now() const {
    std::lock_guard lock(mutex_);
    Now n;
    if (!tracker_) return n;
    n.hasFolder = true;
    n.readOnly = readOnly_;
    n.failing = !tracker_->criticalPersistenceAvailable();
    const auto why = n.failing ? tracker_->view().error : std::nullopt;
    n.noPermission = why && (why->code == "ws.store.permission" || why->code == "ws.store.read_only");
    return n;
}

std::optional<QString> StudioDocument::paidWorkPauseText(const SaveNote::Now& now) {
    // Owner wording (MG-4707, draft).
    if (now.readOnly)
        return tr("Not sent: this song is open read-only in this window, so the answer could not be saved. If another window or program has the song "
                  "open, go on there; otherwise open the song from a folder you can write to, then try again.");
    if (now.failing)
        return tr("Not sent: saving the song is failing. Retry the save (Edit > Retry save, or the save status), then try again.");
    return std::nullopt;
}

ws::SaveTracker* StudioDocument::saveTracker() { return ws_ ? &ws_->tracker : nullptr; }

void StudioDocument::beginPreview(const Composition& preview) {
    if (!ws_) return;
    EditScope editing(editing_);  // MG-4036: a preview of a change to the song shown
    ws_->autosave->beginPreview(preview);
    emit changed();
}

void StudioDocument::cancelPreview() {
    if (!ws_ || !ws_->autosave->previewing()) return;
    ws_->autosave->cancelPreview();
    emit changed();
}

bool StudioDocument::previewing() const { return ws_ && ws_->autosave->previewing(); }

bool StudioDocument::apply(const QString& label, const std::function<Status(Composition&)>& op, QString* error) {
    EditScope editing(editing_);  // MG-4036
    Composition next = comp();
    auto st = op(next);
    if (!st) return fail(qs(st.error().code), qs(st.error().message), error);
    next = keepingMarks(std::move(next));
    if (!locksAllow(next, error)) return false;  // MG-3931: before the question, which could only promise what is refused
    if (lockWarningConfirm_) {  // MG-2213: ask before a tempo, metre or key change reaches locked material
        const auto w = orch::tempoKeyLockWarning(comp(), next);
        if (!w.empty()) {
            const Composition askedAbout = comp();
            if (!lockWarningConfirm_(qs(w.text)))
                return fail(QStringLiteral("doc.lock_warning.cancelled"),
                            tr("Cancelled: the change would reach locked material; nothing changed."), error);
            // MG-4077: the program goes on while the question is open, so another song may be shown by now. The change was
            // made on the old one and would replace it. By content: an earlier edit stored meanwhile is no other song.
            if (toJson(askedAbout).dump() != toJson(comp()).dump())
                return fail(QStringLiteral("doc.lock_warning.song_changed"),
                            tr("Not changed: another song or version was opened while you were asked. Look at it and make the "
                               "change again if you still want it."), error);
        }
    }
    if (ws_) return commitEdit(next, label, error);
    takeClassic(std::move(next), label);
    return true;
}

// MG-3931: one lock rule for both modes. A song folder checks again when it stores the step; the song shown decides here,
// so a refusal comes at once. Views are told to read the song again, because some show the refused value already.
bool StudioDocument::locksAllow(const Composition& next, QString* error) {
    // A locked track may be muted, played solo or grouped (MG-438, MG-516). The bridge says the same when it stores the
    // step, so that no accepted mute is taken back later (MG-3938).
    const auto st = ws_ ? ws::checkPersonEdit(ws_->autosave->working(), next, ws_->bridge->listeningAids())
                        : ws::checkPersonEdit(comp_, next, ws::ListeningAids::Allowed);
    if (st.ok()) return true;
    emit changed();
    return fail(qs(st.error().code), qs(st.error().message), error);
}

Composition StudioDocument::keepingMarks(Composition next) const {
    const Composition& before = ws_ ? ws_->autosave->working() : comp_;
    if (!hasPrivateMarks(before)) return next;
    KeepPrivateMarks options;
    options.at = QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
    keepPrivateMarks(before, next, options);
    return next;
}

void StudioDocument::rememberMarks() {
    auto& marks = classicMarks_[song_];
    if (!marks) marks = std::make_shared<ClassicMarks>();
    std::lock_guard lock(marks->mutex);
    marks->marks = privateMarksOf(comp_);
}

PrivateMarks StudioDocument::presentPrivateMarks() const {
    const PrivateMarks own = privateMarksOf(comp());
    return ws_ ? joinPrivateMarks(own, ws_->service->presentPrivateMarks().marks) : own;
}

std::uint64_t StudioDocument::openedSongNumber() const { return ws_ ? ws_->number : 0; }

std::function<PrivateMarks()> StudioDocument::privateMarksSource() const {
    if (ws_) {
        // A copy in an edit that still waits has its mark only in the window, but the part it was copied from has a stored one.
        return ws_->service->privateMarksSource();
    }
    const auto it = classicMarks_.find(song_);
    const auto marks = it == classicMarks_.end() ? nullptr : it->second;
    return [marks] {
        if (!marks) return PrivateMarks{PrivateState::Unreadable, {}};
        std::lock_guard lock(marks->mutex);
        return marks->marks;
    };
}

ws::EarlierSends StudioDocument::earlierSends() const {
    if (!ws_) {
        ws::EarlierSends none;
        none.noFolder = true;
        if (lastLocalSend_) none.lastLocal = lastLocalSend_();
        return none;
    }
    return ws::earlierSends(ws_->service->store(), ws_->dir.toStdString(), studioDataFolder_.toStdString());
}

bool StudioDocument::changePrivateMarks(ws::PrivateMarksChange change, QString* error) {
    if (ws_) {
        if (!flushKeeping(error)) return false;
        change.branch = ws_->bridge->head().branch.id.str();
        auto r = ws_->service->changePrivateMarks(change, ws::Actor::user());
        if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
        return followCommittedHead(error);
    }
    auto changed = ws::changedPrivateMarks(comp_, change, highestClassicMark_, ws::formatUtc(ws::utcNow()));
    if (!changed.ok()) return fail(qs(changed.error().code), qs(changed.error().message), error);
    takeClassic(std::move(changed).take(), change.add ? tr("Mark private") : tr("Change private marks"));
    emit classicMarksChanged();
    return true;
}

void StudioDocument::takeClassic(Composition c, const QString& label) {
    const ShowsSong shows(*this);
    comp_ = std::move(c);
    if (!loadingSong_) rememberMarks();  // another song gets its own in startSong
    // MG-4465: a new step before the boundary replaces the session's steps after it: the boundary is gone with them
    if (fileBoundary_ && history_.position() < *fileBoundary_) fileBoundary_.reset();
    history_.push(comp_, label.toStdString());
    dirty_ = true;
    ++legacySeq_;
    ok();
    emit changed();
}

bool StudioDocument::setComposition(const Composition& c, const QString& label) {
    EditScope editing(editing_);  // MG-4036
    const Composition next = keepingMarks(c);
    if (!locksAllow(next, nullptr)) return false;
    if (ws_) return commitEdit(next, label, nullptr);
    takeClassic(next, label);
    return true;
}

void StudioDocument::loadForComparisonWithoutLockCheck(const Composition& c, CompareLoadKey) {
    if (!ws_) takeClassic(c, QStringLiteral("compare"));
}

// MG-4036 send-rights: an import gets a fresh mark before it is shown, so a Yes given for an earlier import never covers
// it; the mark lives in this process only (ai::sendrights::importMarks), never in the song.
void StudioDocument::markImport(const Composition& imported) {
    if (!importOrigin(imported)) {
        importMark_.clear();
        return;
    }
    importMark_ = ai::sendrights::newImportMark();
    ai::sendrights::importMarks().remember(edit::canonicalEventHash(imported), importMark_);
}

// After every change: an imported version seen before in this run keeps its mark. A new one takes the current import's
// mark only when it comes from an edit of the song shown (editing_); reached any other way (opening, Undo, Redo, restore,
// a branch switch, a merge, another program's version) it gets a fresh mark, so the person is asked once more and
// another import's Yes never covers it.
void StudioDocument::followImportMark() {
    const Composition& c = comp();
    if (!importOrigin(c)) return;
    const std::string h = edit::canonicalEventHash(c);
    if (const std::string known = ai::sendrights::importMarks().markOf(h); !known.empty()) {
        importMark_ = known;
        return;
    }
    if (!editing_ || importMark_.empty()) importMark_ = ai::sendrights::newImportMark();
    ai::sendrights::importMarks().remember(h, importMark_);
}

Status StudioDocument::loadSong(const Composition& c, const QString& label, std::shared_ptr<const midi::ImportReport> report) {
    markImport(c);  // MG-4036
    const ShowsSong shows(*this);
    const QScopedValueRollback<bool> loading(loadingSong_, true);
    if (ws_) {
        if (auto st = storeSong(c, label); !st.ok()) return st;
    } else {
        path_.clear();  // MG-4457: the project file belongs to the song it replaces, so Save asks for a place
        takeClassic(c, label);  // another song: the locks of the one it replaces do not hold for it
    }
    startSong();
    if (report) importReports_[song_] = std::move(report);
    emit songLoaded();
    return okStatus();
}

// Stored now, not after the delay: the caller tells the person what happened, so it has to know. The new song never waits
// as an edit does; when it cannot be stored, the song shown is still the one that is safe.
Status StudioDocument::storeSong(const Composition& c, const QString& label) {
    QString why;
    if (!flushKeeping(&why)) return Status::fail(lastErrorCode_.toStdString(), why.toStdString());  // MG-4132: the edit stays
    auto r = ws_->bridge->edit(c, label.toStdString());
    if (r.ok() || r.error().code == "ws.bridge.noop") {  // noop: the song shown is the same already
        emit saveStateChanged();
        ok();
        if (r.ok()) emit changed();
        return okStatus();
    }
    Error e = r.error();
    if (e.code == "ws.service.stale") {
        ws_->bridge->refresh();
        tellChanged();
    } else if (e.code == "ws.service.locked" || e.code == "ws.service.lock_change_content") {
        // The folder speaks of a change of locks here, because the new song has none. The person needs to know which.
        constexpr std::size_t kMostNamed = 5;
        const auto locks = orch::brokenLocks(comp(), c);
        std::string text;
        for (std::size_t i = 0; i < std::min(locks.size(), kMostNamed); ++i) text += (i ? "; " : "") + locks[i];
        if (locks.size() > kMostNamed) text += "; and " + std::to_string(locks.size() - kMostNamed) + " more";
        if (!text.empty()) e.message = text;
    }
    fail(qs(e.code), qs(e.message), nullptr);
    return e;
}

std::shared_ptr<const midi::ImportReport> StudioDocument::importReport() const {
    const auto it = importReports_.find(song_);
    return it == importReports_.end() ? nullptr : it->second;
}

void StudioDocument::startSong() {
    song_ = ++songs_;
    songOf_[versionKey(comp())] = numberOf_[versionKey(comp())] = number_ = song_;
    if (!ws_) rememberMarks();
}

bool StudioDocument::otherSongComing() const {
    const auto it = songOf_.find(versionKey(comp()));
    return loadingSong_ || (it != songOf_.end() && it->second != song_);
}

int StudioDocument::shownSong() const {
    const auto it = numberOf_.find(versionKey(comp()));
    return it == numberOf_.end() ? number_ : it->second;
}

int StudioDocument::trackMark(StableId track) const {
    const auto it = trackMarks_->find(track);
    return it == trackMarks_->end() ? 0 : it->second;
}

// `fromElsewhere`: read from the history or a file, so its numbers of tracks say nothing. Two new tracks without notes differ in their
// names only, so the names count here.
void StudioDocument::markTracks(std::uint64_t version, bool fromElsewhere) {
    for (const Track& t : comp().tracks) version = version * 0x9E3779B97F4A7C15ull + std::hash<std::string>{}(t.name);
    auto& kept = marksOf_[version];
    if (kept && (fromElsewhere || !editing_)) {
        trackMarks_ = kept;
        return;
    }
    TrackMarks now;
    for (const Track& t : comp().tracks) {
        const int before = fromElsewhere ? 0 : trackMark(t.id);
        now[t.id] = before ? before : ++lastTrackMark_;
    }
    if (now != *trackMarks_) trackMarks_ = std::make_shared<TrackMarks>(std::move(now));
    kept = trackMarks_;
}

bool StudioDocument::sureOfSong(int number) const { return !unsure_.count(number); }

// For the answers of the store: a loaded song that it refuses later gives the last song back.
void StudioDocument::tellStored() {
    emit changed();
    tellWhenOtherSong();
}

// Also for a version that was read again from the history: not made here just now.
void StudioDocument::tellChanged() {
    tellReadAgain();
    tellWhenOtherSong();
}

void StudioDocument::tellReadAgain() {
    const QScopedValueRollback<bool> reading(readAgain_, true);
    emit changed();
}

// A version that this session has not seen yet counts as one of the song shown.
void StudioDocument::tellWhenOtherSong() {
    const auto it = songOf_.find(versionKey(comp()));
    if (it == songOf_.end() || it->second == song_) return;
    song_ = it->second;
    emit songLoaded();
}

namespace {
// MG-382: "" = branch unknown (no origin); otherwise a branch id.
Result<std::optional<ws::BranchId>> originOf(const QString& originBranch) {
    if (originBranch.isEmpty()) return std::optional<ws::BranchId>{};
    auto id = ws::BranchId::parse(originBranch.toStdString());
    if (!id.ok()) return Error{"ws.bridge.branch", "the branch this result was prepared for is not a branch id"};
    return std::optional<ws::BranchId>(id.value());
}
}  // namespace

bool StudioDocument::approve(const Composition& c, const QString& baseToken, const QString& label, QString* error,
                             const QString& originBranch, const QString& providerProfile, const QString& providerModel,
                             const QString& draftRevision) {
    if (ws_) {
        auto origin = originOf(originBranch);
        if (!origin.ok()) return fail(qs(origin.error().code), qs(origin.error().message), error);
        if (auto g = ws::requireOrigin(ws_->bridge->head().branch, origin.value()); !g.ok())
            return fail(qs(g.error().code), qs(g.error().message), error);  // before the pending edit is stored
        std::optional<ws::RevisionId> draft;  // MG-4147
        if (!draftRevision.isEmpty()) {
            auto id = ws::RevisionId::parse(draftRevision.toStdString());
            if (!id.ok()) return fail(qs(id.error().code), qs(id.error().message), error);
            draft = id.value();
        }
        if (!flushKeeping(error)) return false;
        auto r = ws_->bridge->approve(c, baseToken.toStdString(), label.toStdString(), origin.value(),
                                      providerProfile.isEmpty() ? std::nullopt
                                                                : ws::makeProviderRef(providerProfile.toStdString(), providerModel.toStdString()),
                                      draft);
        if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
        ok();
        emit changed();
        return true;
    }
    if (baseToken != revisionToken())
        return fail(QStringLiteral("ws.service.stale"),
                    tr("The song changed since this result was prepared (%1, now %2); review it again.").arg(baseToken, revisionToken()),
                    error);
    if (const auto st = ws::checkPersonApproval(comp_, c); !st.ok()) return fail(qs(st.error().code), qs(st.error().message), error);
    if (!changedPrivateParts(privateMarksOf(comp_), comp_, c).empty())  // MG-4303
        return fail(QStringLiteral("private.part"), tr("This result would change a part that you marked private. Nothing was changed."), error);
    EditScope editing(editing_);  // MG-4036
    takeClassic(keepingMarks(c), label);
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

bool StudioDocument::undoScoped(const roll::UndoScope& scope, QString* message) {
    if (ws_)
        return fail(QStringLiteral("doc.ws.scoped_undo_unsupported"),
                    tr("Undo in a track or passage is not available for a shared workspace song yet; use Undo."), message);
    for (std::size_t k = history_.cursor(); k >= 1; --k) {
        const Composition* before = history_.stateAt(k - 1);
        const Composition* after = history_.stateAt(k);
        if (!before || !after || !roll::touchesScope(*before, *after, scope)) continue;
        auto r = roll::scopedUndo(*before, *after, comp_, scope, history_.labelAt(k));
        if (!r) return fail(qs(r.error().code), qs(r.error().message), message);
        const QString label = QString::fromStdString(r.value().label);
        const Composition song = r.value().song;
        if (!apply(label, [&](Composition& c) { c = song; return okStatus(); }, message)) return false;
        if (message) *message = label;
        return true;
    }
    return fail(QStringLiteral("pianoroll.undo_nothing_in_scope"), tr("No earlier change touched that track or passage."), message);
}

// Undo or redo in a song folder. Edits that wait are stored first. MG-4132: when another writer stored a version under them
// and nothing was kept before, Undo takes back only the last one and the others stay in the window. Undo takes edits out
// whose save was refused before, and shows the newest stored version; nothing further is undone. Edits whose save failed (a
// full disk) can still be saved, so Undo never costs them: they are saved first, or stay. Redo keeps the edits in every case.
void StudioDocument::stepHistory(bool redo) {
    keptAtSessionEnd_ = false;  // MG-4370
    const bool onlyLast = !redo && !ws_->autosave->kept();
    if (!redo && ws_->autosave->keptAfterRefusal()) ws_->autosave->releaseKept();
    ws_->autosave->setKeepWhenStale(onlyLast);
    QString why;
    const bool stored = redo ? flushKeeping(&why) : flushPending(&why);
    ws_->autosave->setKeepWhenStale(false);
    if (!stored) {
        if (onlyLast && ws_->autosave->keptAfterRefusal()) return takeBackLastEdit(why);
        if (ws_->autosave->hasPending())
            emit undoRefused(redo ? tr("Nothing was redone. %1").arg(why) : tr("Nothing was undone. %1").arg(notSavedWords(why)));
        return;
    }
    if (!(redo ? ws_->bridge->canRedo() : ws_->bridge->canUndo())) return;
    const ShowsSong shows(*this);
    auto r = redo ? ws_->bridge->redo() : ws_->bridge->undo();
    if (r.ok()) {
        ok();
        tellChanged();
        return;
    }
    if (r.error().code == "ws.service.stale") {  // MG-3934: another writer's song, as after a refused edit
        ws_->bridge->refresh();
        tellChanged();
    }
    fail(qs(r.error().code), qs(r.error().message), nullptr);
    const QString reason = qs(ws::refusalReason(r.error()));
    emit undoRefused(redo ? tr("Nothing was redone: %1.").arg(reason) : tr("Nothing was undone: %1.").arg(reason));
}

void StudioDocument::takeBackLastEdit(const QString& why) {
    const ws::FlushResult last = ws_->autosave->takeBackLast();
    emit saveStateChanged();
    tellChanged();
    if (!ws_->autosave->hasPending()) return tellTakenBack(last);  // it was the only one: the newest stored version is shown
    if (last.takenBack.empty()) return;
    emit editsTakenBack(tr("Taken back: %1. %2").arg(qs(last.takenBack.front()), notSavedWords(why)));
}

// MG-4303: going back never makes a part of the same song visible to an AI; another song has its own marks.
void StudioDocument::stepClassic(const Composition& stored) {
    const auto it = songOf_.find(versionKey(stored));
    const bool sameSong = it == songOf_.end() || it->second == song_;
    comp_ = sameSong ? keepingMarks(stored) : stored;
    if (sameSong) rememberMarks();
    else path_.clear();  // MG-4457: as in loadSong
    dirty_ = true;
    ++legacySeq_;
    emit changed();
    if (sameSong) return;
    song_ = it->second;
    rememberMarks();
    emit songLoaded();
}

void StudioDocument::detachPath() {
    if (!ws_) fileBoundary_ = history_.position();  // MG-4465: the song from this step on is the session's song
    path_.clear();
}

// MG-4465: an undo or redo step across the file boundary shows the other song: the file of the song shown is forgotten.
void StudioDocument::dropFileAtBoundary(std::uint64_t before) {
    if (!fileBoundary_) return;
    if (history_.dropped() > *fileBoundary_) {  // the boundary step was dropped: nothing before it can be reached any more
        fileBoundary_.reset();
        return;
    }
    const std::uint64_t after = history_.position(), b = *fileBoundary_;
    if ((before >= b) != (after >= b)) path_.clear();
}

void StudioDocument::undo() {
    if (ws_) return stepHistory(false);
    const ShowsSong shows(*this);
    const std::uint64_t before = history_.position();
    if (auto* c = history_.undo()) {
        dropFileAtBoundary(before);
        stepClassic(*c);
    }
}

void StudioDocument::redo() {
    if (ws_) return stepHistory(true);
    const ShowsSong shows(*this);
    const std::uint64_t before = history_.position();
    if (auto* c = history_.redo()) {
        dropFileAtBoundary(before);
        stepClassic(*c);
    }
}

Status StudioDocument::save(const QString& path) {
    if (ws_) {  // export of the head; the workspace stays the master. MG-342: pending edits are stored first.
        QString why;
        if (!flushKeeping(&why)) return Status::fail(lastErrorCode_.toStdString(), why.toStdString());
        return saveProject(path.toStdString(), ws::withPresentPrivateMarks(ws_->bridge->score(), ws_->service->presentPrivateMarks().marks));  // MG-4340
    }
    auto st = saveProject(path.toStdString(), comp_);
    if (!st) return st;
    path_ = path;
    dirty_ = false;
    clearJournal();
    emit changed();
    return okStatus();
}

Result<bool> StudioDocument::askForOtherSong() {
    if (!otherSongQuestion_) return false;
    if (auto st = otherSongQuestion_(); !st.ok()) return st.error();
    return !ws_ && dirty_;  // Save has stored the changes; after Discard they are still there until the other song is shown
}

Status StudioDocument::load(const QString& path) {
    auto c = loadProject(path.toStdString());
    if (!c) return c.error();  // invalid/corrupt project: document untouched
    const auto givenUp = askForOtherSong();
    if (!givenUp.ok()) return givenUp.error();
    if (ws_)  // one new version by the person, after the edits that wait; history is never replaced
        return loadSong(c.value(), tr("Open project %1").arg(QFileInfo(path).fileName()));
    // MG-4349: read again, because the answer Save may have written this very file. A file that can't be read any more leaves the
    // present song in the window.
    c = loadProject(path.toStdString());
    if (!c) return c.error();
    const ShowsSong shows(*this);
    const QScopedValueRollback<bool> loading(loadingSong_, true);
    markImport(c.value());  // MG-4036 send-rights: a project opened is a new import; marked only after the question (MG-4349)
    comp_ = c.value();
    history_ = UndoHistory(200);
    fileBoundary_.reset();  // MG-4465: a new history
    history_.setByteCap(budget_.undoHistoryBytes);  // MG-548
    history_.push(comp_, "open");
    path_ = path;
    dirty_ = false;
    ++legacySeq_;
    emit changed();
    startSong();
    emit projectOpened();  // MG-404
    if (givenUp.value()) clearJournal();  // MG-4349: the next start does not offer what the person discarded
    return okStatus();
}

Status StudioDocument::autosave() {
    if (ws_) return okStatus();  // attached: every gesture is already committed
    if (journalPath_.isEmpty()) return Status::fail("doc.no_journal", "this window has no recovery journal");
    auto st = RecoveryJournal(journalPath_.toStdString()).append(comp_);
    if (!st && journalRestored_ && st.error().code != "journal.too_large") st = autosaveBesideRestored(st);
    if (st) journalWritten_ = true;  // MG-345: from now on this window owns the journal it wrote
    return st;
}

// MG-4877: the restored file can't be written (read-only, for example). It stays as it is, still marked as this window's, and the
// new state goes into a file beside it; clearJournal deletes both.
Status StudioDocument::autosaveBesideRestored(const Status& refused) {
    const QString restored = journalPath_;
    auto claim = std::move(journalClaim_);
    if (keepJournalForLater()) {
        if (auto st = RecoveryJournal(journalPath_.toStdString()).append(comp_); st.ok()) {
            restoredPath_ = restored;
            restoredClaim_ = std::move(claim);
            return st;
        }
        RecoveryJournal(journalPath_.toStdString()).clear();  // a new name: no half-written file stays behind
    }
    journalPath_ = restored;
    journalClaim_ = std::move(claim);
    journalRestored_ = journalWritten_ = true;
    return refused;
}

bool StudioDocument::hasRecovery() const { return !ws_ && !journalPath_.isEmpty() && QFileInfo::exists(journalPath_) && RecoveryJournal(journalPath_.toStdString()).recoverLatest().ok(); }

// ---- MG-4496: the recovery files at the start --------------------------------------------------------------------------
namespace {
QString journalKey(const QString& path) { return QDir::cleanPath(QFileInfo(path).absoluteFilePath()).toLower(); }
std::mutex& claimsMutex() {
    static std::mutex m;
    return m;
}
std::multiset<QString>& claimsHere() {  // the journal paths that windows of this process use
    static std::multiset<QString> s;
    return s;
}
std::string journalLockName(const QString& key) { return "mg-journal-" + sha256Hex(key.toStdString()).substr(0, 16); }
// The stem without a trailing "-N" (N 2..99): "recovery-3" gives "recovery".
QString journalStem(const QFileInfo& file) {
    const QString base = file.baseName();
    const int dash = base.lastIndexOf('-');
    bool number = false;
    const int n = dash > 0 ? base.mid(dash + 1).toInt(&number) : 0;
    return number && n >= 2 && n <= 99 ? base.left(dash) : base;
}
}  // namespace

struct StudioDocument::JournalClaim {
    QString key;
    platform::NamedProcessLock lock;
    bool got = false;  // B1: no other window of this process had it, and the lock is held or couldn't be created
    explicit JournalClaim(QString k) : key(std::move(k)), lock(journalLockName(key)) {
        bool here = false;
        {
            const std::lock_guard<std::mutex> hold(claimsMutex());
            here = claimsHere().count(key) > 0;
            claimsHere().insert(key);
        }
        got = !here && (lock.acquire(false) || lock.createFailed());
    }
    ~JournalClaim() {
        const std::lock_guard<std::mutex> hold(claimsMutex());
        if (const auto it = claimsHere().find(key); it != claimsHere().end()) claimsHere().erase(it);
    }
};

namespace {
std::function<void(const QString&)>& beforeMarkForTest() {
    static std::function<void(const QString&)> hook;
    return hook;
}
}  // namespace

void StudioDocument::setBeforeMarkForTest(std::function<void(const QString&)> hook) { beforeMarkForTest() = std::move(hook); }

bool StudioDocument::setJournalPath(const QString& p) {
    journalPath_ = p;
    journalRestored_ = false;
    journalClaim_.reset();
    if (p.isEmpty()) return true;
    if (beforeMarkForTest()) beforeMarkForTest()(p);
    journalClaim_ = std::make_shared<JournalClaim>(journalKey(p));
    return journalClaim_->got;
}

std::string StudioDocument::journalLockNameFor(const QString& path) { return journalLockName(journalKey(path)); }

bool StudioDocument::useJournal(const QString& path) {
    const QString before = journalPath_;
    if (setJournalPath(path)) return true;
    (void)setJournalPath(before);
    return false;
}

StudioDocument::RecoveryLook StudioDocument::lookAtRecovery(const QString& path) {
    RecoveryLook look;
    look.path = path;
    const QFileInfo file(path);
    if (path.isEmpty() || !file.isFile() || file.size() == 0) return look;
    look.written = file.lastModified();
    auto song = RecoveryJournal(path.toStdString()).recoverLatest();
    if (song.ok()) {
        look.kind = RecoveryLook::Kind::Song;
        look.song = std::move(song).take();
        return look;
    }
    const Error& e = song.error();
    if (e.code.rfind("io.", 0) == 0) {
        if (!QFileInfo::exists(path)) return look;  // gone in between (N1): nothing to say
        look.kind = RecoveryLook::Kind::CantOpenNow;
        const bool held = !platform::heldFile(mg::pathFromUtf8(path.toStdString())).empty();
        look.reason = held ? QString::fromUtf8(platform::kHeldText.data(), int(platform::kHeldText.size())) : QString::fromStdString(e.message);
        return look;
    }
    const bool newer = e.code == "schema.unknown_version" && e.message.find("newer") != std::string::npos;  // N3 (not a negative one)
    look.kind = newer ? RecoveryLook::Kind::Newer : RecoveryLook::Kind::Damaged;
    look.reason = QString::fromStdString(e.message);
    return look;
}

QStringList StudioDocument::besideJournals() const {
    QStringList found;
    if (ws_ || journalPath_.isEmpty()) return found;
    const QFileInfo home(journalPath_);
    const QString suffix = home.completeSuffix().isEmpty() ? QString() : "." + home.completeSuffix();
    const QString stem = journalStem(home);
    const QString own = journalKey(journalPath_);
    for (int n = 2; n <= 99; ++n) {
        const QString candidate = home.dir().filePath(stem + "-" + QString::number(n) + suffix);
        if (!QFileInfo::exists(candidate)) continue;
        const QString key = journalKey(candidate);
        if (key == own) continue;
        {
            const std::lock_guard<std::mutex> hold(claimsMutex());
            if (claimsHere().count(key) > 0) continue;  // a window of this process writes it
        }
        platform::NamedProcessLock probe(journalLockName(key));
        if (!probe.acquire(false) && !probe.createFailed()) continue;  // a running window of another process writes it
        found << candidate;
    }
    return found;
}

QString StudioDocument::setAsideUnreadableJournal(const QString& path, bool* gone) {
    if (gone) *gone = false;
    if (path.isEmpty()) return {};
    const QFileInfo file(path);
    const QString suffix = file.completeSuffix().isEmpty() ? QString() : "." + file.completeSuffix();
    const QString stamp = QDateTime::currentDateTimeUtc().toString("yyyyMMdd'T'HHmmss'Z'");
    const auto from = mg::pathFromUtf8(path.toStdString());
    for (int n = 1; n <= 99; ++n) {
        const QString target =
            file.dir().filePath(journalStem(file) + ".unreadable-" + stamp + (n > 1 ? "-" + QString::number(n) : QString()) + suffix);
        const Status st = platform::renameFileNoReplace(from, mg::pathFromUtf8(target.toStdString()));  // N2: never over a file
        if (st.ok()) return target;
        if (st.error().code == "io.exists") continue;
        break;
    }
    if (gone) *gone = !QFileInfo::exists(path);
    return {};
}

Status StudioDocument::recoverFrom(const Composition& song) {
    if (auto st = loadSong(song, "recovered from journal"); !st.ok()) return st;
    journalWritten_ = journalRestored_ = true;  // MG-345: the recovered journal is now this window's
    return okStatus();
}

Status StudioDocument::recover() {
    auto c = RecoveryJournal(journalPath_.toStdString()).recoverLatest();
    if (!c) return c.error();
    if (auto st = loadSong(c.value(), "recovered from journal"); !st.ok()) return st;
    journalWritten_ = journalRestored_ = true;  // MG-345: the recovered journal is now this window's
    return okStatus();
}

void StudioDocument::clearJournal(bool force) {
    if (journalPath_.isEmpty() || (!force && !journalWritten_)) return;  // MG-345: never erase another window's recovery
    RecoveryJournal(journalPath_.toStdString()).clear();
    if (!restoredPath_.isEmpty()) RecoveryJournal(restoredPath_.toStdString()).clear();  // MG-4877
    restoredPath_.clear();
    restoredClaim_.reset();
    journalWritten_ = journalRestored_ = false;
}

bool StudioDocument::keepJournalForLater() {
    if (journalPath_.isEmpty()) return false;
    const QFileInfo kept(journalPath_);
    const QString suffix = kept.completeSuffix().isEmpty() ? QString() : "." + kept.completeSuffix();
    const QString stem = journalStem(kept);  // MG-4496: beside "recovery-3.mgj" too the names are "recovery-N.mgj"
    for (int n = 2; n <= 99; ++n) {
        const QString candidate = kept.dir().filePath(stem + "-" + QString::number(n) + suffix);
        if (QFileInfo::exists(candidate)) continue;
        bool claimed = false;
        {
            const std::lock_guard<std::mutex> hold(claimsMutex());
            claimed = claimsHere().count(journalKey(candidate)) > 0;
        }
        if (!claimed) {
            platform::NamedProcessLock probe(journalLockName(journalKey(candidate)));
            claimed = !probe.acquire(false) && !probe.createFailed();  // another studio chose it and hasn't written yet
        }
        if (!claimed && setJournalPath(candidate)) {  // B1: a name another start took first makes it the next number
            journalWritten_ = false;
            return true;
        }
    }
    setJournalPath(QString());  // no free name: no autosave rather than writing into the kept journal
    journalWritten_ = false;
    return false;
}

Status StudioDocument::shutdown(const std::function<void()>& stopDispatch, QString* summary, bool stayOpenWhenTakenBack, ws::WriteWait* wait) {
    if (!ws_) {
        if (stopDispatch) stopDispatch();
        return okStatus();
    }
    saveTimer_->stop();
    checkpointTimer_->stop();
    journalTimer_->stop();
    // MG-4370: nobody is asked now, so a refused edit is not taken back; the hook below keeps it for the next open.
    const bool kept = ws_->autosave->keepOnRefusal();
    if (!stayOpenWhenTakenBack) ws_->autosave->setKeepOnRefusal(true);
    // MG-547: the store in flight is awaited first; the pending rest is then stored by the shutdown sequence itself.
    const auto stayOpen = [this] {  // MG-3934: the person first reads which edits were taken back
        checkpointTimer_->start();
        if (ws_->journal) journalTimer_->start();
        return Status::fail("ws.shutdown.taken_back", "edits that waited were taken back");
    };
    if (ws_->inflight && wait) {  // MG-5402: the writer's own wait for the song
        const auto from = wait->now();
        ws_->inflight->wait();
        wait->waited(wait->now() - from);
    }
    if (ws_->inflight && !settleStore(true).takenBack.empty() && stayOpenWhenTakenBack) return stayOpen();
    const ws::SharedWriteWait shared(wait ? ws_->store.get() : nullptr, wait);
    ws::ShutdownInputs in;
    in.stopWhenTakenBack = stayOpenWhenTakenBack;
    in.service = &*ws_->service;
    in.autosave = &*ws_->autosave;
    in.checkpoints = &*ws_->checkpoints;
    in.stopDispatch = stopDispatch;
    in.keepUnsaved = [this] { return keepUnsavedEdits(); };
    const auto report = ws::gracefulShutdown(in, clock_.elapsed());
    ws_->autosave->setKeepOnRefusal(kept);
    keptAtSessionEnd_ = report.editsKept && !stayOpenWhenTakenBack;
    if (summary) *summary = qs(ws::describeShutdown(report));
    emit saveStateChanged();
    if (report.edits && !report.edits->takenBack.empty()) {
        tellChanged();
        tellTakenBack(*report.edits);
        if (stayOpenWhenTakenBack) return stayOpen();
    }
    if (report.clean || report.readOnly) return okStatus();
    checkpointTimer_->start();  // still open: keep checkpointing while the person decides
    if (ws_->journal) journalTimer_->start();
    if (!report.failures.empty()) {
        Error e = report.failures.front();
        for (const auto& f : report.failures)
            if (f.code.rfind("ws.service.lock", 0) != 0 && f.code != "ws.service.stale") {  // also lock_change_content
                e = f;  // the first failure that is not a refusal of the edit itself
                break;
            }
        return e;
    }
    return Status::fail("ws.shutdown.incomplete", "the close could not be recorded");
}

bool StudioDocument::setClosing(bool closing) {
    askHeldAgainAt_ = 0;
    const bool before = std::exchange(closing_, closing);
    if (before && !closing && givenUpSeq_ != displaySeq_) armSaveTimer();  // not for edits that the person has just given up
    return before;
}

void StudioDocument::keepWaitingEdits() {
    if (!ws_ || !ws_->autosave->hasPending()) return;
    waitingOn_ = ws_->bridge->head().revision.id.str();
    (void)keepUnsavedEdits();  // without a place for the file the edits wait in the window alone, as before
}

bool StudioDocument::putOffDueSave() {
    const auto due = ws_->autosave->deadline();
    if (!due || clock_.elapsed() < *due || !heldWhileClosing()) return false;
    keepWaitingEdits();
    return true;
}

bool StudioDocument::heldWhileClosing() {
    if (!closing_ || !ws_) return false;
    if (clock_.elapsed() < askHeldAgainAt_) return true;
    const ws::SharedWriteWait brief(ws_->store.get(), 250);
    const auto lock = ws_->store->write();  // writes nothing: given back at the end of this function
    if (lock.ok() || lock.error().code != "ws.store.busy") return false;  // any other fault: the save itself meets it and tells it
    askHeldAgainAt_ = clock_.elapsed() + 5000;
    return true;
}

ws::WorkspaceService* StudioDocument::workspaceService() { return ws_ ? &*ws_->service : nullptr; }
StudioDocument::WorkerStoreFactory StudioDocument::workerStoreFactory(int waitMs) const {
    if (!ws_ || !ws_->lock || ws_->dbPath.empty()) return {};
    const std::string db = ws_->dbPath;
    return [db, waitMs]() -> Result<std::unique_ptr<ws::WorkspaceStore>> {
        ws::SqliteOptions o;
        o.busyTimeoutMs = waitMs;
        auto s = ws::SqliteWorkspaceStore::open(db, o);  // this thread's own connection
        if (!s.ok()) return s.error();
        return std::unique_ptr<ws::WorkspaceStore>(std::move(s).take());
    };
}

StudioDocument::WorkerStoreFactory StudioDocument::readStoreFactory() const {
    if (!ws_ || ws_->dbPath.empty()) return {};
    const std::string db = ws_->dbPath;
    const bool leave = ws_->leaveFolderAsItIs;
    return [db, leave]() -> Result<std::unique_ptr<ws::WorkspaceStore>> {
        ws::SqliteOptions o;
        o.readOnly = true;  // never modifies the file
        o.leaveFolderAsItIs = leave;  // MG-2278
        auto s = ws::SqliteWorkspaceStore::open(db, o);
        if (!s.ok()) return s.error();
        return std::unique_ptr<ws::WorkspaceStore>(std::move(s).take());
    };
}

bool StudioDocument::acceptWorkbenchPreview(const ws::WorkbenchPreview& preview, const QString& label, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    if (!flushKeeping(error)) return false;
    auto r = ws::acceptPreview(*ws_->bridge, preview, label.toStdString());
    if (!r.ok()) {
        if (r.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) tellChanged();
        return fail(qs(r.error().code), qs(r.error().message), error);
    }
    ok();
    EditScope editing(editing_);  // MG-4036: the AI action's own result
    emit changed();
    return true;
}

bool StudioDocument::acceptStoredCandidate(const QString& revision, const QString& hash, const QString& baseToken, const QString& label,
                                           QString* error, const QString& originBranch) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    auto origin = originOf(originBranch);
    if (!origin.ok()) return fail(qs(origin.error().code), qs(origin.error().message), error);
    if (auto g = ws::requireOrigin(ws_->bridge->head().branch, origin.value()); !g.ok())
        return fail(qs(g.error().code), qs(g.error().message), error);
    if (!flushKeeping(error)) return false;
    auto id = ws::RevisionId::parse(revision.toStdString());
    if (!id.ok()) return fail(qs(id.error().code), qs(id.error().message), error);
    auto r = ws::acceptStoredCandidate(*ws_->bridge, id.value(), hash.toStdString(), baseToken.toStdString(), label.toStdString(),
                                       origin.value());
    if (!r.ok()) {
        if (r.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) tellChanged();
        return fail(qs(r.error().code), qs(r.error().message), error);
    }
    ok();
    EditScope editing(editing_);  // MG-4036: the AI action's own result, prepared on the song shown
    emit changed();
    return true;
}

bool StudioDocument::followCommittedHead(QString* error) {
    if (!ws_) return true;
    if (!flushKeeping(error)) return false;
    const ShowsSong shows(*this);
    auto r = ws_->bridge->refresh();
    if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
    ok();
    // Also when this bridge made the commit itself (refresh() then reports no change): views re-read the song once.
    (void)r;
    emit changed();
    emit saveStateChanged();
    return true;
}

std::optional<ws::RevisionId> StudioDocument::mainSeen() const {
    if (!ws_) return std::nullopt;
    const ws::Snapshot& shown = ws_->bridge->head();
    return shown.branch.kind == ws::BranchKind::Main ? shown.revision.id : ws_->mainSeen;
}

void StudioDocument::sawMain(const ws::RevisionId& version) {
    if (ws_) ws_->mainSeen = version;
}

bool StudioDocument::activeBranchIsAt(const ws::RevisionId& version) const {
    if (!ws_) return true;
    if (const auto all = ws_->service->branches(); all.ok())
        for (const auto& b : all.value())
            if (b.id == ws_->bridge->head().branch.id) return b.head == version;
    return true;
}

StudioDocument::PlanStatus StudioDocument::planStatus() const {
    PlanStatus s;
    if (ws_) {
        const auto v = ws::planViewOf(ws_->bridge->head().envelope);
        s.state = qs(std::string(ws::planStateName(v.state)));
        const bool closed = !v.planText.empty() && presentPrivateMarks().any();  // MG-4303: also for a closed copy, and a mark on another branch
        s.planText = qs(closed ? withPrivateLine(v.planText) : v.planText);
        s.detachReason = qs(v.detachReason);
        return s;
    }
    if (auto it = comp_.metadata.find(ws::kPlanMirrorKey); it != comp_.metadata.end()) {
        s.state = QStringLiteral("legacy");
        s.planText = qs(hasPrivateMarks(comp_) ? withPrivateLine(it->second) : it->second);  // MG-4340
    }
    return s;
}

std::optional<bool> StudioDocument::stepGuard() const { return gen::newSongGuard(&comp_, padBassGuard_, guardNewSongs_); }

bool StudioDocument::commitPlan(const QString& source, std::uint64_t seed, const QString& baseToken, const QString& label, QString* error,
                                bool personAccepts) {
    engineSwaps_.clear();  // MG-4278: what an earlier plan needed says nothing about this one
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("No song workspace is open."), error);
    if (!flushKeeping(error)) return false;
    ws::CompileRequest req{source.toStdString(), seed, baseToken.toStdString(), label.toStdString()};
    padBassRepairs_.clear();
    tuningKept_.clear();
    req.guardPadBass = stepGuard();  // MG-1544
    req.padBassRepairs = &padBassRepairs_;
    req.engineSwaps = &engineSwaps_;
    req.tuningKept = &tuningKept_;
    req.personAccepts = personAccepts;  // MG-4378
    auto r = ws::compilePlan(*ws_->bridge, req);
    if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
    ok();
    EditScope editing(editing_);  // MG-4036
    emit changed();
    return true;
}

Status StudioDocument::saveDraft(const QString& key, const QString& text, bool stage) {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "drafts are kept only in a song workspace");
    auto& cp = *ws_->checkpoints;
    if (auto st = cp.setDraft(key.toStdString(), text.toStdString()); !st) return st;
    auto r = stage ? cp.stage(clock_.elapsed()) : cp.saveNow(clock_.elapsed());
    emit saveStateChanged();
    if (!r.ok()) return r.error();
    return okStatus();
}

Status StudioDocument::saveDraftOn(const QString& branchId, const QString& key, const QString& text) {
    if (!ws_ || branchId == activeBranchId()) return saveDraft(key, text, true);
    auto other = ws::CheckpointScheduler::create(*ws_->service, branchId.toStdString(), nullptr, {}, clock_.elapsed());
    if (!other.ok()) return other.error();
    if (const auto& held = other->heldBack())  // MG-4743: nobody sees that an older text would stand for a damaged one
        return Status::fail(held->code, ws::isDamageCode(held->code)
                                            ? std::string("the newest saved draft of that branch could not be read, and nothing is stored over it")
                                            : "the saved drafts of that branch could not be checked (" + held->message + ")");
    if (auto st = other->setDraft(key.toStdString(), text.toStdString()); !st) return st;
    auto r = other->stage(clock_.elapsed());
    return r.ok() ? okStatus() : Status(r.error());
}

bool StudioDocument::restoredPlanApplied() const { return ws_ && ws_->restored.planApplied; }

QString StudioDocument::olderTextsBroughtBack() const {
    if (!ws_ || ws_->restored.broughtBack.empty()) return {};
    QStringList names;
    for (const auto& key : ws_->restored.broughtBack) {
        const QString name = key == "mgl.source"                    ? tr("song text")
                             : key == composer::kBriefDraftKey      ? tr("brief")
                             : key == composer::kProviderDraftKey   ? tr("provider")
                                                                    : tr("composer session");
        if (!names.contains(name)) names << name;
    }
    const QString when = QLocale().toString(QDateTime::fromMSecsSinceEpoch(ws_->restored.savedAt.ms), QLocale::ShortFormat);
    return tr("An earlier opening of this song did not show what had been typed on branch %1. It is back, as it was saved on %2: %3.")
        .arg(activeBranch(), when, names.join(QStringLiteral(", ")));
}

std::vector<ws::UnreadableDraftNote> StudioDocument::unreadableDrafts() const { return ws_ ? ws_->unreadable : std::vector<ws::UnreadableDraftNote>{}; }

QString StudioDocument::unreadableDraftsText(const std::vector<ws::UnreadableDraftNote>& drafts) const {
    if (!ws_) return {};
    const ws::Snapshot& shown = ws_->bridge->head();
    return qs(ws::unreadableDraftsText(drafts, shown.branch.name, shown.revision.sequence));
}

QString StudioDocument::uncheckedDraftsText() const {
    return ws_ && ws_->unchecked ? qs(ws::uncheckedDraftsText(ws_->unchecked->message, ws_->bridge->head().revision.sequence)) : QString();
}

std::optional<QString> StudioDocument::draft(const QString& key) const {
    if (!ws_) return std::nullopt;
    auto d = ws_->checkpoints->draft(key.toStdString());
    if (!d) return std::nullopt;
    return qs(*d);
}

Status StudioDocument::setDraftDirty(const QString& key, const QString& text) {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "drafts are kept only in a song workspace");
    return ws_->checkpoints->setDraft(key.toStdString(), text.toStdString());
}

Status StudioDocument::setCheckpointInterval(qint64 intervalMs) {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "checkpoints apply to a song workspace");
    ws::CheckpointOptions o{intervalMs};
    if (auto st = ws::validateCheckpointOptions(o); !st) return st;
    auto next = ws::CheckpointScheduler::create(*ws_->service, ws_->bridge->branch(), &ws_->tracker, o, clock_.elapsed());
    if (!next.ok()) return next.error();
    if (ws_->unchecked) next->holdBack(*ws_->unchecked);  // MG-4743
    for (const auto& [k, v] : ws_->checkpoints->bundle().all()) (void)next->setDraft(k, v);  // keep unsaved changes dirty
    ws_->checkpoints.reset();
    ws_->checkpoints.emplace(std::move(next).take());
    return okStatus();
}

Status StudioDocument::checkpointStage() {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "checkpoints apply to a song workspace");
    auto r = ws_->checkpoints->stage(clock_.elapsed());
    emit saveStateChanged();
    return r.ok() ? okStatus() : Status(r.error());
}

Status StudioDocument::checkpointClose() {
    if (!ws_) return Status::fail("doc.ws.no_workspace", "checkpoints apply to a song workspace");
    auto r = ws_->checkpoints->close(clock_.elapsed());
    emit saveStateChanged();
    return r.ok() ? okStatus() : Status(r.error());
}

qint64 StudioDocument::checkpointInterval() const { return ws_ ? ws_->checkpoints->options().intervalMs : 0; }

Status StudioDocument::keepDraftsNow() {
    if (!ws_ || ws_->bridge->readOnly() || !ws_->checkpoints->nextDue()) return okStatus();
    auto r = ws_->checkpoints->saveNow(clock_.elapsed());
    emit saveStateChanged();
    return r.ok() ? okStatus() : Status(r.error());
}

const ws::CheckpointView* StudioDocument::checkpointView() const { return ws_ ? &ws_->checkpoints->view() : nullptr; }

bool StudioDocument::requestJournalMaintenance() {
    if (!ws_ || !ws_->journal) return false;
    (void)ws_->journal->run(clock_.elapsed());  // the report is read later through journalReport(); never waited for here
    return true;
}

std::optional<ws::MaintenanceReport> StudioDocument::journalReport() const {
    if (!ws_ || !ws_->journal) return std::nullopt;
    return ws_->journal->lastReport();
}

void StudioDocument::onCheckpointTimer() {
    if (!ws_ || ws_->bridge->readOnly()) return;
    if (const auto due = ws_->checkpoints->nextDue(); !due || clock_.elapsed() < *due || heldWhileClosing()) return;  // MG-5402
    const bool hadError = ws_->checkpoints->view().error.has_value();
    auto r = ws_->checkpoints->tick(clock_.elapsed());
    if (!r.ok() || (r.value() && hadError)) emit saveStateChanged();
}

Status StudioDocument::attachWorkspace(const QString& dir, const QString& title, ws::OpenObserver observer) {
    return attachOnce(dir, title, true, observer);
}

// MG-4856: refused before the question about an unsaved song, so nobody saves or discards for a song that cannot open.
Status StudioDocument::openWorkspace(const QString& dir, const QString& title, ws::OpenObserver observer) {
    if (!ws_ && !opening_)  // otherwise attachOnce has the reason
        if (auto song = requireSongIn(dir); !song.ok()) return song;
    return attachOnce(dir, title, false, observer);
}

// Reading a file that is only online can take a while, so the window keeps painting and offers Cancel meanwhile.
Status StudioDocument::requireSongIn(const QString& dir) {
    const QScopedValueRollback<bool> busy(opening_, true);
    auto task = std::async(std::launch::async, [d = QDir(dir).absolutePath().toStdString()] { return ws::requireSong(d); });
    bool cancel = false;
    while (task.wait_for(std::chrono::milliseconds(20)) != std::future_status::ready) {
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        if (openWait_ && openWait_(true)) cancel = true;
    }
    if (auto song = task.get(); !song.ok()) return song;
    return cancel ? Status::fail("doc.open.cancelled", "opening the song workspace was cancelled; nothing was changed") : okStatus();
}

Status StudioDocument::attachOnce(const QString& dir, const QString& title, bool mayCreate, const ws::OpenObserver& observer) {
    if (ws_) return Status::fail("doc.ws.attached", "a workspace is already attached");
    const auto givenUp = askForOtherSong();  // MG-4349: before the folder is touched, so Cancel leaves no trace in it
    if (!givenUp.ok()) return givenUp.error();
    // MG-4049 (reader K): one open at a time, whichever way it comes (the window's open, a New Song way): while an open
    // waits for its check and handles events, a second one is refused instead of attaching another song first.
    if (opening_) return Status::fail("doc.open.busy", tr("A song is being opened; wait until it is open.").toStdString());
    opening_ = true;
    upgradedInOpen_ = false;
    struct Done {
        bool& flag;
        ~Done() { flag = false; }
    } done{opening_};
    auto st = attachImpl(dir, title, false, mayCreate, observer);
    if (st.ok() && givenUp.value()) clearJournal();  // MG-4349: as in load()
    if (st.ok() && !journalWritten_) journalClaim_.reset();  // MG-4877: a song folder needs no recovery file; the next window may offer it
    if (st.ok()) {  // MG-4350: once per successful attach, whichever door it came from; the busy guard has ended
        opening_ = false;
        emit workspaceAttached();
    }
    // MG-4114: a stored-object damage message names the newest version using the object, its date, names and the part.
    // Read-only open after the failed attach released everything; when it cannot be opened the message stays as it is.
    if (st.ok() || !ws::isDamageCode(st.error().code) || !ws::firstContentHash(st.error().message)) return st;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return st;
    Error e = st.error();
    e.message = ws::withDamageContext(*store.value(), e.code, e.message);
    return e;
}

bool StudioDocument::holdsSong(const QString& dir) {
    return QFileInfo::exists(QDir(dir).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
}

Status StudioDocument::lookIntoSong(const QString& dir, const std::function<void(ws::WorkspaceService&)>& look) {
    ws::SqliteOptions o;
    o.readOnly = true;  // never upgrades or changes the file, and takes no lock
    o.busyTimeoutMs = 250;
    auto store = ws::SqliteWorkspaceStore::open(QDir(dir).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString(), o);
    if (!store.ok()) return store.error();
    auto song = ws::WorkspaceService::open(*store.value());
    if (!song.ok()) return song.error();
    look(song.value());
    return okStatus();
}

Status StudioDocument::writeSongFolder(const QString& dir, const QString& title, const std::function<Status(ws::WorkspaceService&)>& write) {
    auto opened = ws::openWorkspaceDirectory(QDir(dir).absolutePath().toStdString(), MIDIGENESIS_VERSION);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly) return Status::fail("ws.lock.held", opened->diagnosis.message);
    auto service = ws::WorkspaceService::create(*opened->store, title.toStdString());
    if (!service.ok()) return service.error();
    return write(service.value());
}

std::optional<ws::StagedMerge> StudioDocument::stageMerge(const QString& source, const ws::MergeScope& scope, QString* error) {
    if (!ws_) {
        fail(QStringLiteral("doc.ws.no_workspace"), tr("Merging needs a song workspace."), error);
        return std::nullopt;
    }
    auto s = ws::stageMerge(*ws_->service, ws_->bridge->head().branch.id.str(), source.toStdString(), scope);
    if (!s.ok()) {
        fail(qs(s.error().code), qs(s.error().message), error);
        return std::nullopt;
    }
    ok();
    return std::move(s).take();
}

bool StudioDocument::commitMerge(const ws::StagedMerge& staged, const std::vector<ws::ConflictResolution>& resolutions, const QString& label,
                                 QString* error, QString* newNumbers, const std::vector<ApprovedFinding>& approvedFindings) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Merging needs a song workspace."), error);
    if (auto g = ws::requireOrigin(ws_->bridge->head().branch, staged.target.id, staged.target.name); !g.ok())
        return fail(qs(g.error().code), qs(g.error().message), error);
    if (!flushKeeping(error)) return false;
    ws::StagedMerge ready = staged;
    if (!staged.clean()) {
        auto r = ws::resolveConflicts(staged, resolutions);
        if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
        ready = std::move(r).take();
    }
    const auto findings = ws::semanticFindings(ready);
    ws::MergeCommitOptions options;  // MG-4773: approved only when the person saw and accepted every finding of this very song
    options.acceptSemantic = std::all_of(findings.begin(), findings.end(), [&](const ws::SemanticFinding& f) {
        const std::string sentence = ws::semanticFindingText(f);
        return std::any_of(approvedFindings.begin(), approvedFindings.end(),
                           [&](const ApprovedFinding& a) { return a.key == f.key && a.sentence == sentence; });
    });
    auto c = ws::commitMerge(*ws_->bridge, ready, label.toStdString(), options);
    if (!c.ok()) {
        if (c.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) tellChanged();
        return fail(qs(c.error().code), qs(c.error().message), error);
    }
    if (newNumbers) *newNumbers = qs(ws::newNumbersText(ready));
    ok();
    emit changed();
    return true;
}

bool StudioDocument::previewRestore(const QString& target, QString* summary, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Restoring needs a song workspace."), error);
    auto p = ws::previewRestore(*ws_->service, ws_->bridge->head().branch.id.str(), target.toStdString());
    if (!p.ok()) return fail(qs(p.error().code), qs(p.error().message), error);
    if (summary) *summary = p->nothingToRestore ? tr("The chosen version has the same content as the current one.") : qs(p->summary);
    ok();
    return true;
}

bool StudioDocument::restoreVersion(const QString& target, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Restoring needs a song workspace."), error);
    if (!flushKeeping(error)) return false;
    const ShowsSong shows(*this);
    auto r = ws::restoreVersion(*ws_->bridge, target.toStdString(), "restore " + target.toStdString());
    if (!r.ok()) {
        if (r.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) tellChanged();
        return fail(qs(r.error().code), qs(r.error().message), error);
    }
    ok();
    tellChanged();
    return true;
}

QList<StudioDocument::HistoryEntry> StudioDocument::historyEntries(int limit) const {
    QList<HistoryEntry> out;
    if (!ws_) return out;
    const std::string branch = ws_->bridge->head().branch.id.str();
    std::vector<ws::RevisionSummary> all;
    if (limit > 0) {
        auto h = ws_->service->history(branch, static_cast<std::size_t>(std::min(limit, 1000)));
        if (!h.ok()) return out;
        all = std::move(h.value());
    } else {  // MG-2255: every version, one bounded page at a time
        auto h = ws_->service->history(branch, 1000);
        if (!h.ok()) return out;
        all = std::move(h.value());
        while (!all.empty() && !all.back().record.parents.empty()) {
            auto next = ws_->service->historyFrom(branch, all.back().record.parents.front().str(), 1000);
            if (!next.ok() || next->empty()) break;
            all.insert(all.end(), next->begin(), next->end());
        }
    }
    std::map<std::string, std::string> names;
    if (auto n = ws_->service->namedVersions(); n.ok())
        for (const auto& v : n.value()) names[v.revision.str()] += (names[v.revision.str()].empty() ? "" : ", ") + v.name;
    for (const auto& r : all) {
        QString text = tr("Version %1: %2").arg(r.record.sequence).arg(qs(r.record.reason.substr(0, 80)));
        if (auto it = names.find(r.record.id.str()); it != names.end()) text += tr(" (%1)").arg(qs(it->second));
        out.push_back(HistoryEntry{qs(r.record.id.str()), text, r.record.sequence});
    }
    return out;
}

QList<StudioDocument::CandidateEntry> StudioDocument::candidateEntries() const {
    QList<CandidateEntry> out;
    if (!ws_) return out;
    auto list = ws::listCandidateVersions(*ws_->service);
    if (!list.ok()) return out;
    for (const auto& c : list.value()) {
        QString via = c.provider ? tr(" via %1 (%2)").arg(qs(c.provider->profile), qs(c.provider->model)) : QString();
        out.push_back(CandidateEntry{qs(c.revision.str()), qs(c.hash),
                                     tr("Version %1 by %2%3 on %4: %5").arg(c.sequence).arg(qs(c.role), via, qs(c.branch), qs(c.reason.substr(0, 80)))});
    }
    return out;
}

bool StudioDocument::promoteToAlternative(const QString& revision, const QString& hash, const QString& alternative, const QString& versionName,
                                          QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Promoting needs a song workspace."), error);
    ws::PromotionRequest req{revision.toStdString(), hash.toStdString(), alternative.toStdString(), versionName.toStdString(),
                             "promoted from the studio", std::nullopt};
    auto r = ws_->service->promoteCandidate(req, ws::Actor::user());
    if (!r.ok()) return fail(qs(r.error().code), qs(r.error().message), error);
    ok();
    return true;
}

std::optional<ws::StagedPromotion> StudioDocument::stagePromotion(const QString& revision, const QString& hash, QString* error) {
    if (!ws_) {
        fail(QStringLiteral("doc.ws.no_workspace"), tr("Promoting needs a song workspace."), error);
        return std::nullopt;
    }
    auto s = ws::stagePromotion(*ws_->service, ws_->bridge->head().branch.id.str(), revision.toStdString(), hash.toStdString());
    if (!s.ok()) {
        fail(qs(s.error().code), qs(s.error().message), error);
        return std::nullopt;
    }
    ok();
    return std::move(s).take();
}

namespace {
std::atomic<bool>& acceptedRecordFails() {  // MG-4112 test seam (setAcceptedRecordFailsForTest)
    static std::atomic<bool> fails{false};
    return fails;
}
}  // namespace

bool StudioDocument::acceptPromotion(const ws::StagedPromotion& staged, const QString& label, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Promoting needs a song workspace."), error);
    if (auto g = ws::requireOrigin(ws_->bridge->head().branch, staged.merge.target.id, staged.merge.target.name); !g.ok())
        return fail(qs(g.error().code), qs(g.error().message), error);
    if (!flushKeeping(error)) return false;
    auto c = ws::commitPromotion(*ws_->bridge, staged, label.toStdString());
    if (!c.ok()) {
        if (c.error().code == "ws.service.stale" && ws_->bridge->refresh().ok()) tellChanged();
        return fail(qs(c.error().code), qs(c.error().message), error);
    }
    promotionNote_.clear();
    Status rec = acceptedRecordFails().load()
                     ? Status::fail("doc.test.record_fails", "the accepted record was made to fail by the test seam")
                     : recordProposalAccepted(staged.candidate.str(), ws_->bridge->head().revision.id.str());
    if (!rec.ok()) {
        // MG-4112 (reader K): the music is stored; the person is told that the record is missing, and why. MG-2901: the list says
        // "accepted" all the same, as the new version names the proposal.
        qWarning("the candidate was accepted but its accepted proposal record could not be written: %s", rec.error().code.c_str());
        promotionNote_ = tr("The record that its proposal was accepted could not be stored (%1: %2); the proposal is listed as accepted all the same.")
                             .arg(qs(rec.error().code), qs(rec.error().message));
    }
    ok();
    emit changed();
    return true;
}

// MG-4112: a candidate that `studio proposals` staged and the window promotes gets the accepted record the command line
// writes (src/cli/studio/studio_proposals.cpp, cmdProposalsAccept): the staged record's fields with state accepted, the
// time and accepted_revision, as event studio.proposal.accepted on the candidate. A proposal already accepted, or rejected and
// not reinstated (MG-4888), gets nothing; a candidate no proposal staged gets nothing.
Status StudioDocument::recordProposalAccepted(const std::string& candidate, const std::string& acceptedRevision) {
    static constexpr const char* kSchema = "mg.studio.proposal/1";  // the names of src/cli/studio/studio_proposal_records.h
    static constexpr const char* kStaged = "studio.proposal.staged";
    static constexpr const char* kAccepted = "studio.proposal.accepted";
    if (!ws_ || !ws_->service) return okStatus();
    Json record;
    {
        auto rd = ws_->service->store().read();
        if (!rd.ok()) return rd.error();
        auto evs = rd.value()->eventsFor(candidate);  // oldest first
        if (!evs.ok()) return evs.error();
        // MG-4888, MG-2900: a version that is rejected now gets no accepted record.
        if (auto id = ws::RevisionId::parse(candidate); id.ok())
            if (auto open = ws::refuseRejectedCandidate(*rd.value(), id.value()); !open.ok())
                return open.error().code == "ws.promote.rejected" ? okStatus() : open;
        for (const auto& e : evs.value()) {
            if (e.kind != kStaged && e.kind != kAccepted) continue;
            auto j = Json::parse(e.payload);
            if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kSchema || j.value()["id"].asString() != candidate) continue;
            if (e.kind != kStaged) return okStatus();  // already decided
            if (record.isNull()) record = j.value();
        }
    }
    if (record.isNull()) return okStatus();
    const ws::UtcTime at = ws::utcNow();
    record["state"] = "accepted";
    record["at"] = ws::formatUtc(at);
    record["accepted_revision"] = acceptedRevision;
    ws::IdGenerator ids;
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = ws_->service->store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kAccepted, candidate, record.dump(), at}); !s.ok()) return s;
    return tx.value()->commit();
}

QStringList StudioDocument::versionNames() const {
    QStringList out;
    if (!ws_) return out;
    auto names = ws_->service->namedVersions();
    if (!names.ok()) return out;
    for (const auto& n : names.value()) out << qs(n.name);
    return out;
}

QString StudioDocument::activeBranch() const { return ws_ ? qs(ws_->bridge->head().branch.name) : QString(); }
QString StudioDocument::activeBranchId() const { return ws_ ? qs(ws_->bridge->head().branch.id.str()) : QString(); }

QStringList StudioDocument::branchNames() const {
    QStringList out;
    if (!ws_) return out;
    auto all = ws_->service->branches();
    if (!all.ok()) return out;
    for (const auto& b : all.value())
        if (!b.archived) out << qs(b.name);
    return out;
}

namespace {
// MG-4350: the branch the studio window last showed, kept as a view preference of the song. Only the studio writes this
// scope (startOnShownBranch); checkpoints are not used, because other writers make them too (the workspace
// command checkpoint.create, src/workspace/commands.cpp:173, used by the CLI and MCP; plan_bridge.cpp:213;
// composer/quickstart.cpp:312), so a newer checkpoint from outside the window never chooses the branch a song opens on.
constexpr const char* kShownBranchScope = "studio.window";
constexpr const char* kShownBranchKey = "shownBranch";

// A song last used by a studio that did not remember the branch: when main has no close at its end and the newest record of
// the song is a close with the window's own drafts, the window last showed that branch. The close records of Run controls
// and of commands hold no such drafts and never count; anything unclear gives "main", where the question is then asked.
std::string branchClosedBefore(ws::WorkspaceService& service) {
    const auto onMain = service.latestCheckpoint("main");
    if (!onMain.ok() || !onMain.value() || onMain.value()->record.reason == ws::CheckpointReason::Close) return "main";
    const auto branches = service.branches();
    if (!branches.ok()) return "main";
    std::string newest = "main";
    ws::UtcTime at = onMain.value()->record.createdAt;
    bool closedByWindow = false;
    for (const auto& b : branches.value()) {
        if (b.archived || b.name == "main") continue;
        const auto last = service.latestCheckpoint(b.id.str());
        if (!last.ok()) return "main";
        if (!last.value() || last.value()->record.createdAt.ms <= at.ms) continue;
        newest = b.id.str();
        at = last.value()->record.createdAt;
        closedByWindow = last.value()->record.reason == ws::CheckpointReason::Close && last.value()->draft &&
                         ws::DraftBundle::parse(*last.value()->draft).ok();
    }
    return closedByWindow ? newest : std::string("main");
}

// MG-4340: with the marks of the other branches, like every file made from one version. Marks that can't be read close the
// file too, also when the song folder only fails right now: in doubt it is private (MG-4303), and the person can settle it.
Composition withMarksForFile(const Composition& song, const PrivateMarks& present) {
    return ws::withPresentPrivateMarks(song, present);
}

// The branch to open: the one the window last showed when it still exists and is not archived, else "main". Reads only;
// anything that cannot be read gives "main", so an open never fails here.
std::string shownBranch(ws::WorkspaceService& service) {
    auto shown = service.viewPreference(kShownBranchScope, kShownBranchKey);
    if (!shown.ok()) return "main";
    if (!shown.value() || shown.value()->empty()) return branchClosedBefore(service);
    auto branches = service.branches();
    if (!branches.ok()) return "main";
    for (const auto& b : branches.value())
        if (!b.archived && b.id.str() == *shown.value()) return b.id.str();
    return "main";
}

// Marks the start of the session on the branch the window shows now, then remembers the branch. In this order: a branch
// without a start mark would hide a crash, so without the mark the song still opens on the branch shown before, which has
// one. A failure never blocks the open or the switch. Read-only songs are never written.
void startOnShownBranch(ws::WorkspaceService& service, ws::CheckpointScheduler& checkpoints, const std::string& branchId, qint64 now) {
    if (service.readOnly() || !checkpoints.stage(now).ok()) return;
    const auto known = service.viewPreference(kShownBranchScope, kShownBranchKey);
    if (known.ok() && known.value() && *known.value() == branchId) return;
    (void)service.setViewPreference(kShownBranchScope, kShownBranchKey, branchId);
}

// MG-5220, MG-4743: what is to be said about the typed text of a branch, before this window's start mark. The music never waits for it:
// when the text can't be checked, nothing of it is shown, its records stay as they are, and `unchecked` says why.
struct TypedText {
    ws::RestoredTexts restored;
    std::vector<ws::UnreadableDraftNote> unreadable;
    std::optional<Error> unchecked;
};
TypedText lookAtTypedText(ws::WorkspaceService& service, const std::string& branch, ws::CheckpointScheduler& checkpoints) {
    const auto failed = [&](const Error& why) {
        checkpoints.holdBack(why);
        TypedText none;
        none.unchecked = why;
        return none;
    };
    if (const auto& held = checkpoints.heldBack(); held && !ws::isDamageCode(held->code)) return failed(Error(*held));
    auto restored = ws::restoredTexts(service, branch);
    if (!restored.ok()) return failed(restored.error());
    auto unreadable = ws::unreadableDrafts(service, branch, restored.value());
    if (!unreadable.ok()) return failed(unreadable.error());
    return {std::move(restored).take(), std::move(unreadable).take(), std::nullopt};
}
}  // namespace

bool StudioDocument::switchBranch(const QString& branch, tl::SharedSelection* selection, QString* error) {
    if (!ws_) return fail(QStringLiteral("doc.ws.no_workspace"), tr("Branches exist only in a song workspace."), error);
    if (branch == activeBranch() || branch == activeBranchId()) {  // no-op
        ok();
        return true;
    }
    // Read the target first (nothing is written when it is unknown, archived or unreadable).
    auto target = ws::resolveSwitchTarget(*ws_->service, branch.toStdString());
    if (!target.ok()) return fail(qs(target.error().code), qs(target.error().message), error);
    const ShowsSong shows(*this);
    // The person's work on the leaving branch stays there: transient preview dropped, pending edit stored, drafts kept.
    cancelPreview();
    if (!flushKeeping(error)) return false;
    if (auto saved = keepDraftsNow(); !saved.ok()) return fail(qs(saved.error().code), qs(saved.error().message), error);
    auto bridge = ws::DocumentBridge::attach(*ws_->service, target->branch.id.str());
    if (!bridge.ok()) return fail(qs(bridge.error().code), qs(bridge.error().message), error);
    auto cps = ws::CheckpointScheduler::create(*ws_->service, target->branch.id.str(), &ws_->tracker, ws_->checkpoints->options(),
                                               clock_.elapsed());
    if (!cps.ok()) return fail(qs(cps.error().code), qs(cps.error().message), error);
    TypedText typed = lookAtTypedText(*ws_->service, target->branch.id.str(), cps.value());
    auto draft = typed.unchecked ? Result<ws::DraftReopenReport>(*typed.unchecked)  // MG-1638: before the start mark below
                                 : ws::restoredDraftReport(*ws_->service, target->branch.id.str(), &bridge->head());
    const ws::AutosaveOptions autosaveOptions = ws_->autosave->options();
    const bool asyncStore = ws_->autosave->asyncStore();
    saveTimer_->stop();
    ws_->autosave.reset();  // refers to the bridge
    ws_->checkpoints.reset();
    ws_->mainSeen = mainSeen();  // MG-5308
    ws_->bridge.emplace(std::move(bridge).take());
    ws_->bridge->setListeningAids(ws::ListeningAids::Allowed);
    ws_->autosave.emplace(ws::EditAutosave::create(*ws_->bridge, ws_->tracker, autosaveOptions).take());
    ws_->autosave->setAsyncStore(asyncStore);
    ws_->autosave->setClock(saveClock(*ws_));  // MG-1835
    ws_->checkpoints.emplace(std::move(cps).take());
    ws_->restored = std::move(typed.restored);
    ws_->unreadable = std::move(typed.unreadable);
    ws_->unchecked = std::move(typed.unchecked);
    ws_->reopenedDraft = draft.ok() ? std::move(draft).take() : ws::draftReopenFailure(ws_->bridge->head(), draft.error());
    lastCarry_.reset();
    if (selection) {
        auto carried = std::make_shared<tl::CarriedSelection>(tl::carrySelection(tl::selectionStateOf(*selection), ws_->bridge->score()));
        tl::applyCarried(*selection, *carried);
        lastCarry_ = std::move(carried);
    }
    startOnShownBranch(*ws_->service, *ws_->checkpoints, ws_->bridge->branchId().str(), clock_.elapsed());  // MG-4350: the next open shows this branch
    ok();
    emit saveStateChanged();
    tellReadAgain();  // MG-4749: the head of the other branch may be an older song
    return true;
}

Result<std::optional<ws::SalvageReport>> StudioDocument::salvageReport() const {
    if (!ws_) return std::optional<ws::SalvageReport>();
    auto reader = ws_->store->read();
    if (!reader.ok()) return reader.error();
    return ws::storedSalvageReport(*reader.value());
}

const ws::RecoveryScan* StudioDocument::recoveryScan() const { return scan_.get(); }

static QString rescueText(ws::WorkspaceService& service, const std::optional<ws::RevisionId>& exported) {
    const auto note = ws::rescueNote(service, exported);
    return note.ok() ? qs(note->text) : QObject::tr("What stays only in the song folder could not be counted: %1").arg(qs(note.error().message));
}

QString StudioDocument::rescueNoteText() const {
    if (!ws_) return {};
    // A change that could not be stored is in the file, but in no version: then the last stored version is another one too.
    const bool stored = !ws_->autosave->hasPending();
    return rescueText(*ws_->service, stored ? std::optional(ws_->bridge->head().revision.id) : std::nullopt);
}

const ws::DraftReopenReport* StudioDocument::reopenedDraft() const {
    return ws_ && ws_->reopenedDraft.acceptedRevision == ws_->bridge->head().revision.id ? &ws_->reopenedDraft : nullptr;
}

QString StudioDocument::recoverySummary() const {
    if (!scan_) return {};
    QString s = tr("Previous session: %1.").arg(qs(std::string(ws::sessionConditionName(scan_->condition))));
    for (const auto& r : scan_->reasons) s += " " + qs(r) + ".";
    if (!recoveryTake_.isEmpty()) s += " " + recoveryTake_;  // MG-3816
    if (scan_->nextTask) s += tr(" Next task: %1 (%2).").arg(qs(scan_->nextTask->role), qs(std::string(ws::taskStatusName(scan_->nextTask->status))));
    if (!scan_->pendingProposals.empty()) s += tr(" %1 proposal(s) wait for your review.").arg(scan_->pendingProposals.size());
    return s;
}

Status StudioDocument::attachImpl(const QString& dir, const QString& title, bool forceReadOnly, bool mayCreate, const ws::OpenObserver& observer) {
    if (ws_) return Status::fail("doc.ws.attached", "a workspace is already attached");
    // MG-550: each phase is reported before it starts; a cancel request is honoured only before anything is written.
    // MG-4049 (reader K): once this open has upgraded the song file, Cancel is no longer honoured (the file was written).
    auto proceed = [&](ws::OpenPhase p) { return !observer || observer(p) || !ws::openPhaseCancellable(p) || upgradedInOpen_; };
    const Status cancelled = Status::fail("doc.open.cancelled", "opening the song workspace was cancelled; nothing was changed");
    if (!proceed(ws::OpenPhase::Lock)) return cancelled;
    if (mayCreate && !QDir().mkpath(dir)) return Status::fail("ws.lock.dir", "the workspace folder cannot be created");
    const std::string d = QDir(dir).absolutePath().toStdString();
    auto link = std::make_unique<WorkspaceLink>();
    auto attempt = ws::ProjectLock::tryAcquire(d, MIDIGENESIS_VERSION);
    if (!attempt.ok()) return attempt.error();
    link->lock = std::move(attempt.value().lock);
    if (forceReadOnly && link->lock) {  // MG-346: the person chose to look without writing
        (void)link->lock->releaseAsFound();  // MG-2278 (FR-002): the session marker keeps its bytes
        link->lock.reset();
    }
    link->leaveFolderAsItIs = forceReadOnly;
    // MG-4049: the song file's integrity report, before anything is stored; damage opens the song read-only. An old
    // file that is damaged cannot be shown read-only (that needs the upgrade): it is refused, neither upgraded nor changed.
    // The check is part of the database phase, reported once before it (MG-550: each phase once, in order).
    if (!proceed(ws::OpenPhase::Database)) return cancelled;  // the link releases the lock
    damage_ = checkSongFile((QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString(), observer, true, forceReadOnly);
    if (damage_.unreadable) return *damage_.unreadable;  // MG-4909
    if (damage_.cancelRequested) return cancelled;  // Cancel during the check: nothing was stored (the link releases the lock)
    if (!damage_.problems.isEmpty() && damage_.beforeUpgrade) return oldDamagedRefusal(damage_);
    if (!damage_.problems.isEmpty() && link->lock) {
        link->lock->release();
        link->lock.reset();
    }
    // MG-4856: the file went away since openWorkspace() looked (a sync program); the store open below would make a new one.
    if (!mayCreate)
        if (auto song = requireSongIn(dir); !song.ok()) return song;
    ws::SqliteOptions opt;
    opt.readOnly = link->lock == nullptr;  // another instance holds the project: read-only second opener (MG-325)
    opt.leaveFolderAsItIs = forceReadOnly && opt.readOnly;  // MG-2278 (FR-002): a declined recovery writes nothing in the song folder
    // MG-5235: every way to open a song in the studio comes through here; nothing has written to the song file yet.
    if (damage_.olderVersion > 0 && !opt.readOnly)
        if (auto st = mayUpgrade(dir); !st.ok()) return st;  // the link releases the lock
    // MG-4049 (reader K): the store open below upgrades an older file (after its safety copy): no Cancel from here on.
    if (damage_.beforeUpgrade && !opt.readOnly) upgradedInOpen_ = true;
    auto store = ws::openSongFile((QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString(), opt);  // MG-4859: held since the check
    if (!store.ok()) return store.error();
    link->store = std::move(store).take();
    link->dbPath = (QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString();
    if (damage_.beforeUpgrade && !opt.readOnly) {  // MG-4049: the whole report after the upgrade, before anything is stored
        if (auto st = recheckAfterUpgrade(*link, observer); !st.ok()) return st;
        opt.readOnly = link->lock == nullptr;  // damage found then: read-only from here on
    }
    auto svc = ws::WorkspaceService::open(*link->store);
    if (!svc.ok() && svc.error().code == "ws.service.no_workspace" && !opt.readOnly && mayCreate)
        svc = ws::WorkspaceService::create(*link->store, title.toStdString());
    if (!svc.ok()) return svc.error();
    link->service.emplace(std::move(svc).take());
    if (!proceed(ws::OpenPhase::Head)) return cancelled;
    std::string shown;  // MG-4049: a damaged newest version is shown as the newest version that reads intact
    auto bridge = damage_.problems.isEmpty() ? ws::DocumentBridge::attach(*link->service, shownBranch(*link->service))
                                             : ws::DocumentBridge::attachNewestIntact(*link->service, "main", &shown);
    if (!bridge.ok()) return bridge.error();
    if (!shown.empty()) {
        damage_.damagedNewest = true;
        damage_.shownRevision = qs(shown);
    }
    link->bridge.emplace(std::move(bridge).take());
    link->bridge->setListeningAids(ws::ListeningAids::Allowed);  // MG-3938: the person's own edits, as in a classic song
    if (link->bridge->head().branch.kind != ws::BranchKind::Main)  // MG-5308: main as it is at the opening
        if (const auto all = link->service->branches(); all.ok())
            for (const auto& b : all.value())
                if (b.kind == ws::BranchKind::Main) link->mainSeen = b.head;
    auto autosave = ws::EditAutosave::create(*link->bridge, link->tracker, ws::AutosaveOptions{0, 0});  // MG-342: at once
    if (!autosave.ok()) return autosave.error();
    link->autosave.emplace(std::move(autosave).take());
    link->autosave->setClock(saveClock(*link));  // MG-1835
    // MG-343: periodic checkpoint of drafts and session data; the stage checkpoint marks the start of this session.
    auto cps = ws::CheckpointScheduler::create(*link->service, link->bridge->branch(), &link->tracker, {}, clock_.elapsed());
    if (!cps.ok()) return cps.error();
    link->checkpoints.emplace(std::move(cps).take());
    TypedText typed = lookAtTypedText(*link->service, link->bridge->branch(), *link->checkpoints);
    link->restored = std::move(typed.restored);
    link->unreadable = std::move(typed.unreadable);
    link->unchecked = std::move(typed.unchecked);
    for (auto bad : damage_.drafts) {  // of the whole song, from the check
        if (std::any_of(link->unreadable.begin(), link->unreadable.end(), [&](const auto& known) { return known.record.id == bad.record.id; })) continue;
        if (link->unchecked && bad.record.branch == link->bridge->branchId()) bad.older.reset();  // no older one is shown
        link->unreadable.push_back(std::move(bad));
    }
    std::stable_sort(link->unreadable.begin(), link->unreadable.end(),
                     [](const auto& a, const auto& b) { return a.record.createdAt.ms > b.record.createdAt.ms; });
    // MG-1638: what the draft in the editor is, before this session writes its own start mark (which is the newest record then). A
    // failure to read it never blocks the open, and it is said.
    auto draft = link->unchecked ? Result<ws::DraftReopenReport>(*link->unchecked)
                                 : ws::restoredDraftReport(*link->service, link->bridge->branchId().str(), &link->bridge->head());
    link->reopenedDraft = draft.ok() ? std::move(draft).take() : ws::draftReopenFailure(link->bridge->head(), draft.error());
    // MG-346: judge the previous session before this session writes its own start marker. Read-only, no provider.
    if (!proceed(ws::OpenPhase::RecoveryScan)) return cancelled;
    scan_.reset();
    if (!forceReadOnly) {  // the read-only reopen after the question keeps what the question said
        recoveryTake_.clear();
        recoveryTakeNotes_.clear();
        recoveryExportFailure_.clear();
        recoveryExportNote_.clear();
    }
    readKeptEdits(*link, QDir(dir).absolutePath());  // MG-4370
    // MG-551 follow-up: the head the bridge just read and verified is reused (one head read per open, not two).
    if (auto scan = ws::scanRecovery(*link->service, link->bridge->branch(), &link->bridge->head()); scan.ok()) {
        ws::RecoveryScan found = std::move(scan).take();
        if (found.needsAttention())
            for (const auto& k : keptEdits_) found.reasons.push_back("edits were not saved and are kept: " + ws::keptEditNames(k.edit));
        scan_ = std::make_shared<const ws::RecoveryScan>(std::move(found));
        if (!link->bridge->readOnly() && scan_->needsAttention()) {
            // MG-3816: the music since the last approved take; a failure is said and never blocks the recovery.
            if (auto take = orch::lastApprovedTake(*link->service, scan_->head); take.ok()) {
                const QString when = QLocale().toString(QDateTime::fromMSecsSinceEpoch(take->approvedAt.ms), QLocale::ShortFormat);
                recoveryTake_ = qs(orch::recoveryTakeText(take.value(), when.toStdString()));
                recoveryTakeNotes_ = qs(orch::recoveryTakeDetails(take.value()));
            } else {
                recoveryTake_ = qs(orch::recoveryTakeFailure(take.error().code));
            }
            const RecoveryChoice choice = recoveryDecider_ ? recoveryDecider_(*scan_) : RecoveryChoice{ws::RecoveryAction::Recover, {}};
            if (choice.action != ws::RecoveryAction::Recover) {
                if (choice.action == ws::RecoveryAction::Export) {  // MG-4350: a failed export is said; the song opens all the same
                    const Status written = choice.exportPath.isEmpty() || QFileInfo::exists(choice.exportPath)
                                               ? Status::fail("ws.recovery.exists", "export needs a new file; an existing file is never overwritten")
                                               : saveProject(choice.exportPath.toStdString(), withMarksForFile(scan_->head.envelope.score, link->service->presentPrivateMarks().marks));
                    if (!written.ok()) recoveryExportFailure_ = qs(written.error().message);
                    else recoveryExportNote_ = rescueText(*link->service, scan_->head.revision.id);  // MG-1624
                }
                auto keep = scan_;
                // nothing was written; the lock is released before the read-only open. MG-2278 (FR-002): after the song file is
                // closed, the lock file gets back the bytes it had, so the session marker stays as the declined session left it.
                auto held = std::move(link->lock);
                link.reset();
                if (held) (void)held->releaseAsFound();
                auto st = attachImpl(dir, title, true, false, observer);
                scan_ = keep;
                return st;
            }
            // Cancellable only here, before the recovery marks are written as one committed step.
            if (!proceed(ws::OpenPhase::Recovery)) return cancelled;
            ws::RequestJournal journal(*link->store);
            journal.setSaveTracker(&link->tracker);  // MG-4707 FR-003
            auto rec = ws::recoverSession(*link->service, journal, link->bridge->branch(), &link->bridge->head());
            if (!rec.ok()) return rec.error();
            scan_ = std::make_shared<const ws::RecoveryScan>(std::move(rec).take());
        }
    }
    (void)proceed(ws::OpenPhase::SessionStart);
    startOnShownBranch(*link->service, *link->checkpoints, link->bridge->branchId().str(), clock_.elapsed());  // MG-4350
    // MG-833 (RP-178 F5-06): studio provider attempts left reserved or dispatched by an earlier run (crash, or an answer that could
    // not be recorded) are marked uncertain and stay charged at their reservation; nothing is sent or resent. The
    // workspace lock makes this process the only writer. Read-only openers leave the ledger untouched.
    if (!link->bridge->readOnly()) {
        // Only the studio's own record-only periods ("studio ...", MainWindow::spendPeriod): attempts reserved
        // for request-journal intents (MG-494) wait for the person's explicit send and are recovered by the journal.
        if (auto periods = ws::budgetPeriods(*link->store); periods.ok())
            for (const auto& p : periods.value())
                if (p.exists && p.label.rfind("studio ", 0) == 0) (void)ws::ProviderBudgetLedger(*link->store).recoverInterrupted(p.label);
    }
    (void)proceed(ws::OpenPhase::Services);
    // MG-344: journal maintenance on its own thread and connection (short busy timeout: a reset fold never holds the
    // writer lock waiting for readers). Only for a writable write-ahead-log workspace; failure to start is not fatal.
    if (!link->bridge->readOnly() && link->store->durability().cls == ws::DurabilityClass::Durable) {
        const std::string dbPath = (QDir(dir).absolutePath() + "/" + ws::kDatabaseFileName).toStdString();
        auto m = ws::JournalMaintainer::start([dbPath]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
            ws::SqliteOptions o;
            o.busyTimeoutMs = 50;
            auto s = ws::SqliteWorkspaceStore::open(dbPath, o);
            if (!s.ok()) return s.error();
            return std::shared_ptr<ws::WorkspaceStore>(std::move(s).take());
        });
        if (m.ok()) link->journal = std::move(m).take();
        // MG-547: the writer thread (own connection) that stores completed edits off the UI thread once a debounce is
        // configured. Failure to start keeps synchronous stores (no edit is lost either way).
        auto w = ws::WriterQueue::start([dbPath]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
            auto s = ws::SqliteWorkspaceStore::open(dbPath, ws::SqliteOptions{});
            if (!s.ok()) return s.error();
            return std::shared_ptr<ws::WorkspaceStore>(std::move(s).take());
        });
        if (w.ok()) link->writer = std::move(w).take();
    }
    // MG-348: backups of this song (default folder <workspace>/backups; a read-only opener backs up only on request).
    link->dir = QDir(dir).absolutePath();
    {
        ws::BackupPolicy bp;
        bp.root = QDir(link->dir).filePath(QStringLiteral("backups")).toStdString();
        bp.enabled = !link->bridge->readOnly();
        auto sched = ws::BackupScheduler::create(*link->store, ws::sqliteStoreOpener(), bp);
        if (sched.ok()) link->backups.emplace(std::move(sched).take());
    }
    const ShowsSong shows(*this);
    saveNote_->follow(nullptr, false);  // MG-4707: before the earlier song's tracker goes
    ws_ = std::move(link);
    ws_->service->forgetStoredHere();  // MG-1835: what the opening itself stored is no save of the person
    ws_->confirmedSaves.clear();
    saveNote_->follow(&ws_->tracker, ws_->bridge->readOnly());
    removeStoredKeptEdits();
    if (observer) (void)observer(ws::OpenPhase::Done);
    checkpointTimer_->start();
    if (ws_->journal) journalTimer_->start();
    path_.clear();
    dirty_ = false;
    ok();
    const QScopedValueRollback<bool> loading(loadingSong_, true);
    emit changed();
    startSong();
    emit projectOpened();  // MG-404
    return okStatus();
}

// ---------------- MG-4049 damaged song ----------------

// The whole-history integrity report (MG-4113 AC-2: checked on opening) on its own read-only connection, made, used and
// closed on a worker thread; the window keeps processing events meanwhile. A new song folder has nothing to check.
// MG-4049: a file that needed its schema upgrade was checked without it; after the upgraded open the whole report runs
// again. Damage found then closes the writable open and opens the song read-only, before anything else is stored.
Status StudioDocument::recheckAfterUpgrade(WorkspaceLink& link, const ws::OpenObserver& observer) {
    damage_ = checkSongFile(link.dbPath, observer, false);  // after the upgrade: no Cancel (the file was written)
    if (damage_.unreadable) return *damage_.unreadable;  // MG-4909
    if (damage_.problems.isEmpty()) return okStatus();
    link.store.reset();
    if (link.lock) {
        link.lock->release();
        link.lock.reset();
    }
    ws::SqliteOptions ro;
    ro.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open(link.dbPath, ro);
    if (!store.ok()) return store.error();
    link.store = std::move(store).take();
    return okStatus();
}

// MG-5235: only the person's yes lets the upgrade start.
Status StudioDocument::mayUpgrade(const QString& dir) const {
    if (!upgradeDecider_)
        return Status::fail("doc.open.upgrade_not_asked",
                            tr("This song was saved by an older version of MidiGenesis and has to be upgraded before it can be opened. This window "
                               "can't ask you, so the song was not opened. Its song file was not changed.")
                                .toStdString());
    if (upgradeDecider_(QDir(dir).absoluteFilePath(QString::fromLatin1(ws::kMigrationBackupDirectoryName)))) return okStatus();
    return Status::fail("doc.open.cancelled", tr("The song was not opened. Its song file was not changed.").toStdString());
}

Status StudioDocument::oldDamagedRefusal(const SongDamage& damage) {
    std::vector<std::string> found;
    for (const QString& p : damage.problems) found.push_back(p.toStdString());
    const bool exportHelps = !ws::olderExportAdvice(found).empty();  // MG-4961
    return Status::fail("ws.health.corrupt", tr("The song file is damaged (%1) and was written by an older version, so it "
                                                "cannot be shown read-only. It was neither upgraded nor changed; restore a "
                                                "backup as a new workspace instead.")
                                                 .arg(damage.problems.front())
                                                 .toStdString() +
                                             (exportHelps ? tr(" Without a backup, midigenesis_ws export can take out what is readable.").toStdString()
                                                          : std::string()));
}

namespace {
std::mutex& songCheckHoldMutex() {
    static std::mutex m;
    return m;
}
std::function<void()>& songCheckHoldSlot() {
    static std::function<void()> hold;
    return hold;
}
std::function<void()> songCheckHold() {
    std::lock_guard<std::mutex> g(songCheckHoldMutex());
    return songCheckHoldSlot();
}
}  // namespace

void StudioDocument::setAcceptedRecordFailsForTest(bool fails) { acceptedRecordFails().store(fails); }

void StudioDocument::setSongCheckHoldForTest(std::function<void()> hold) {
    std::lock_guard<std::mutex> g(songCheckHoldMutex());
    songCheckHoldSlot() = std::move(hold);
}

StudioDocument::SongDamage StudioDocument::checkSongFile(const std::string& dbPath, const ws::OpenObserver& observer,
                                                         bool cancellable, bool leaveFolderAsItIs) const {
    SongDamage out;
    if (!QFileInfo::exists(QString::fromStdString(dbPath))) {
        out.checkRan = true;
        return out;
    }
    struct Report {
        std::vector<std::string> problems;
        std::vector<ws::UnreadableDraftNote> drafts;
        std::string error, code;
        std::optional<Error> notReadable;  // MG-4859
        bool ran = false;
        bool offThread = false;
        bool beforeUpgrade = false;
        int olderVersion = 0;
    };
    const auto windowThread = std::this_thread::get_id();
    const std::function<void()> hold = songCheckHold();
    auto task = std::async(std::launch::async, [dbPath, windowThread, hold, leaveFolderAsItIs]() {
        Report r;
        r.offThread = std::this_thread::get_id() != windowThread;
        if (hold) hold();
        ws::SqliteOptions ro;
        ro.readOnly = true;
        ro.integrityCheckOnly = true;  // an old or empty file is checked as it is; the real open upgrades it
        ro.leaveFolderAsItIs = leaveFolderAsItIs;  // MG-2278
        auto store = ws::openSongFile(dbPath, ro);  // MG-4859
        if (!store.ok()) {
            if (ws::songFileNotReadable(store.error().code)) r.notReadable = store.error();
            r.error = store.error().code + ": " + store.error().message;
            r.code = store.error().code;
            return r;
        }
        r.beforeUpgrade = store.value()->schemaPending();
        auto found = [&]() -> Result<std::vector<std::string>> {
            if (!r.beforeUpgrade) return store.value()->songProblems();  // MG-5015
            // MG-4947: the whole check of an older song, its recorded upgrade steps included, before the upgrade.
            auto older = store.value()->olderFormat();
            if (older.ok()) return std::move(older.value().problems);
            if (older.error().code == "ws.store.invalid") return store.value()->fileProblems();  // a file without tables
            return older.error();
        }();
        if (!found.ok()) {
            r.error = found.error().code + ": " + found.error().message;
            r.code = found.error().code;
            return r;
        }
        r.problems = std::move(found).take();
        if (r.beforeUpgrade) {  // MG-5235
            const auto about = store.value()->diagnostics();
            if (!about.ok()) {
                r.error = about.error().code + ": " + about.error().message;
                r.code = about.error().code;
                return r;
            }
            r.olderVersion = about->userVersion;
        }
        // MG-4050: the history check (version graph, each version's content and commit record) in the same off-thread
        // check, once at the opening; an old file not yet upgraded gets the file check only.
        if (!r.beforeUpgrade) {
            if (auto svc = ws::WorkspaceService::open(*store.value()); svc.ok()) {
                for (auto& p : ws::historyProblems(svc.value())) r.problems.push_back(std::move(p));
                if (!r.problems.empty())  // MG-4743: which drafts are damaged; when that can't be told the lines above still stand
                    if (auto drafts = ws::damagedDrafts(svc.value()); drafts.ok()) r.drafts = std::move(drafts).take();
            } else if (svc.error().code != "ws.service.no_workspace") r.problems.push_back(ws::unreadableHistory(svc.error()));
        }
        if (!r.beforeUpgrade) ws::nameDamageLines(*store.value(), r.problems);  // MG-4114: the window names the version too
        r.ran = true;
        return r;
    });
    // The window keeps painting; the phase was reported once before the check (the observer is not called again here).
    // FR-007: the open's wait callback shows the progress ("Checking the song file", Cancel) and handles the person's
    // input in its modal dialog, so the window answers while the check runs; a second open is refused (doc.open.busy).
    (void)observer;
    bool cancel = false;
    while (task.wait_for(std::chrono::milliseconds(20)) != std::future_status::ready) {
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        if (openWait_ && openWait_(cancellable) && cancellable) cancel = true;
    }
    Report r = task.get();
    out.cancelRequested = cancel;
    out.checkRan = r.ran;
    out.beforeUpgrade = r.beforeUpgrade;
    out.olderVersion = r.olderVersion;
    out.checkedOffWindowThread = r.offThread;
    if (cancellable && r.notReadable) {  // MG-4859: held by another program or only online; the answer names the cause
        out.unreadable = r.notReadable;
    } else if (!r.ran && (r.notReadable || ws::songCouldNotBeRead(r.code))) {  // MG-4909: it may be healthy, so nobody is sent back to a backup
        // Not cancellable: the check after the upgrade, so the file was changed.
        const QString said = cancellable ? tr("The song could not be checked (%1). Nothing was changed. Close other programs that use it and open it again.")
                                         : tr("The song was upgraded, but it could not be checked (%1). Close other programs that use it and open it again.");
        out.unreadable = Error{r.code, said.arg(qs(r.error)).toStdString()};
    } else if (!r.ran) {
        out.problems << tr("the integrity check could not run (%1)").arg(qs(r.error));
    }
    for (const auto& p : r.problems) out.problems << qs(p);
    out.drafts = std::move(r.drafts);
    return out;
}

std::optional<Error> StudioDocument::damageRefusal() const {
    if (!ws_ || damage_.problems.isEmpty()) return std::nullopt;
    return Error{"ws.health.corrupt", tr("Not stored: the song file is damaged (%1). Nothing is stored into it.").arg(damage_.problems.front()).toStdString()};
}

// ---------------- MG-348 backups ----------------

Status StudioDocument::configureBackups(ws::BackupPolicy policy) {
    if (!ws_ || !ws_->backups) return Status::fail("doc.ws.no_workspace", "backups apply to a song workspace");
    if (policy.root.empty()) policy.root = QDir(ws_->dir).filePath(QStringLiteral("backups")).toStdString();
    auto st = ws_->backups->setPolicy(std::move(policy));
    emit backupStatusChanged();
    return st;
}

Result<std::optional<ws::BackupInfo>> StudioDocument::tickBackups() {
    if (!ws_ || !ws_->backups) return Error{"doc.ws.no_workspace", "backups apply to a song workspace"};
    auto r = ws_->backups->tick(ws::utcNow());
    emit backupStatusChanged();
    return r;
}

Result<ws::BackupInfo> StudioDocument::backupNow(ws::BackupReason reason, const QString& label) {
    if (!ws_ || !ws_->backups) return Error{"doc.ws.no_workspace", "backups apply to a song workspace"};
    auto r = ws_->backups->backupNow(ws::utcNow(), reason, label.toStdString());
    emit backupStatusChanged();
    return r;
}

std::optional<ws::BackupStatus> StudioDocument::backupStatus() const {
    if (!ws_ || !ws_->backups) return std::nullopt;
    return ws_->backups->status();
}

Status StudioDocument::refreshBackups() {
    if (!ws_ || !ws_->backups) return Status::fail("doc.ws.no_workspace", "backups apply to a song workspace");
    return ws_->backups->refresh(ws::utcNow());
}

QString StudioDocument::backupStatusText() const {
    if (!ws_ || !ws_->backups) return {};
    QString text = qs(ws::describeBackupStatus(ws_->backups->status(), ws::utcNow()));
    // MG-1394: copies made before a file upgrade are kept beside the backups.
    if (auto copies = ws::listMigrationCopies(ws_->dir.toStdString()); copies.ok() && !copies->empty())
        text += QLatin1Char(' ') + qs(ws::describeMigrationCopies(copies.value()));
    return text;
}

Result<ws::ArchiveReport> StudioDocument::exportArchive(const QString& target) {
    if (!ws_ || !ws_->store) return Error{"doc.ws.no_workspace", "portable archives are made from a song workspace"};
    QString error;
    if (!flushKeeping(&error)) return Error{lastErrorCode_.toStdString(), error.toStdString() + " Nothing was exported."};
    ws::ArchiveRequest request;
    request.target = target.toUtf8().toStdString();
    return ws::exportArchive(*ws_->store, request, ws::sqliteStoreOpener());
}

Result<QString> StudioDocument::archiveSizeText() const {
    if (!ws_ || !ws_->store) return Error{"doc.ws.no_workspace", "portable archives are made from a song workspace"};
    auto reader = ws_->store->read();
    if (!reader.ok()) return reader.error();
    const auto size = ws::estimateArchive(*reader.value(), ws::ArchiveRequest{});  // the choices of exportArchive
    if (!size.ok()) return size.error();
    return qs(ws::archiveEstimateText(size.value()));
}

QString StudioDocument::workspaceFolder() const { return ws_ ? ws_->dir : QString(); }

// ---------------- MG-350 disk failures ----------------

std::optional<ws::DiskFault> StudioDocument::saveFault() const {
    if (!ws_) return std::nullopt;
    const ws::SaveView v = ws_->tracker.view();
    if (v.state != ws::SaveState::Failed || !v.error) return std::nullopt;
    return ws::classifyStoreFailure(*v.error);
}

Composition StudioDocument::songForCopy(const Composition& song) const { return withMarksForFile(song, presentPrivateMarks()); }

Status StudioDocument::saveRecoveryCopy(const QString& folder, QString* writtenPath) {
    auto r = ws::writeRecoveryCopy(folder.toStdString(), songForCopy(comp()), ws::utcNow(), workspaceFolder().toStdString());
    if (!r.ok()) return r.error();
    if (writtenPath) *writtenPath = qs(r.value());
    return okStatus();
}

// ---------------- MG-4370 edits that could not be saved ----------------

void StudioDocument::followUnsavedEdits() {
    if (!ws_) return;
    if (!ws_->autosave->kept()) {
        // MG-5402: edits that wait beside a question of the close stay in the file until a save has moved the stored version on.
        if (waitingOn_ && ws_->autosave->hasPending() && *waitingOn_ == ws_->bridge->head().revision.id.str()) return;
        waitingOn_.reset();
        return removeUnsavedEditsFile();  // stored, or taken out by the person
    }
    if (!keepTimer_->isActive()) keepTimer_->start();
}

void StudioDocument::removeUnsavedEditsFile() {
    keepTimer_->stop();
    if (!unsavedFile_) return;
    (void)ws::removeKeptEdit(unsavedFile_->folder, unsavedFile_->edit.id);  // left over: the next open compares it with the song
    unsavedFile_.reset();
}

void StudioDocument::giveUpUnsavedEdits() {
    removeUnsavedEditsFile();
    givenUpSeq_ = displaySeq_;
}

Status StudioDocument::keepUnsavedEdits() {
    keepTimer_->stop();
    if (!ws_ || ws_->bridge->readOnly() || !ws_->autosave->hasPending() || givenUpSeq_ == displaySeq_) return okStatus();
    const auto why = ws_->autosave->keptReason();
    ws::KeptEdit edit;
    edit.reasonCode = why ? why->code : std::string("ws.autosave.flush");
    if (unsavedFile_ && unsavedFileSeq_ == displaySeq_ && unsavedFile_->edit.reasonCode == edit.reasonCode) return okStatus();
    edit.id = unsavedFile_ ? unsavedFile_->edit.id : std::string();
    edit.created = unsavedFile_ ? unsavedFile_->edit.created : ws::utcNow();
    edit.refused = why && ws::isRefusal(*why);
    edit.reasonWords = !why ? std::string("the save did not finish") : edit.refused ? ws::refusalReason(*why) : ws::personFaultText(*why);
    edit.workspace = ws_->bridge->head().workspace.str();
    edit.branch = ws_->bridge->branchId().str();
    edit.baseRevision = ws_->bridge->head().revision.id.str();
    edit.steps = ws_->autosave->pendingLabels();
    edit.song = ws_->autosave->working();
    std::string folder = ws_->dir.toStdString();
    Status written = ws::writeKeptEdit(folder, edit);
    if (!written.ok() && !keptSecondFolder_.isEmpty()) {
        folder = keptSecondFolder_.toStdString();
        written = ws::writeKeptEdit(folder, edit);
    }
    if (!written.ok()) return written;
    if (unsavedFile_ && unsavedFile_->folder != folder) (void)ws::removeKeptEdit(unsavedFile_->folder, edit.id);
    edit.song = Composition{};
    unsavedFile_ = KeptFile{folder, std::move(edit)};
    unsavedFileSeq_ = displaySeq_;
    return okStatus();
}

void StudioDocument::readKeptEdits(WorkspaceLink& link, const QString& folder) {
    keptEdits_.clear();
    unreadableKept_.clear();
    unsavedFile_.reset();
    givenUpSeq_.reset();
    keptAtSessionEnd_ = false;
    if (link.bridge->readOnly()) return;  // asked at the next open that can write
    const std::string song = link.bridge->head().workspace.str();
    for (const QString& place : {folder, keptSecondFolder_}) {
        if (place.isEmpty()) continue;
        ws::KeptEdits found = ws::readKeptEdits(place.toStdString(), song);
        for (const auto& name : found.unreadable) unreadableKept_ << qs(name);
        for (auto& e : found.edits) keptEdits_.push_back({place.toStdString(), std::move(e)});
    }
    std::stable_sort(keptEdits_.begin(), keptEdits_.end(),
                     [](const KeptFile& a, const KeptFile& b) { return a.edit.created < b.edit.created; });
}

// The program can end between the save and the removal of the file.
void StudioDocument::removeStoredKeptEdits() {
    std::erase_if(keptEdits_, [&](const KeptFile& k) {
        auto newest = ws_->service->snapshot(k.edit.branch);
        return newest.ok() && toJson(newest->envelope.score).dump() == toJson(k.edit.song).dump() &&
               ws::removeKeptEdit(k.folder, k.edit.id).ok();
    });
}

namespace {
QString freeBranchName(const std::vector<ws::BranchRecord>& branches, const QString& stem) {
    QString name = stem;
    const auto taken = [&] { return std::any_of(branches.begin(), branches.end(), [&](const ws::BranchRecord& b) { return qs(b.name) == name; }); };
    for (int n = 2; taken(); ++n) name = QStringLiteral("%1 (%2)").arg(stem).arg(n);
    return name;
}

bool madeOn(const ws::KeptEdit& edit, const ws::Snapshot& shown) {
    return edit.branch == shown.branch.id.str() && edit.baseRevision == shown.revision.id.str();
}
}  // namespace

Result<QString> StudioDocument::storeBeside(const Composition& song, const QString& stem, const QString& label) {
    if (!ws_) return Error{"doc.ws.no_workspace", "no song folder is open"};
    if (ws_->bridge->readOnly()) return Error{"ws.lock.held", "the song folder is open for reading only"};
    const ws::Snapshot& head = ws_->bridge->head();
    auto envelope = ws::envelopeWithScore(head.envelope, song, "manual edit: " + label.toStdString());
    if (!envelope.ok()) return envelope.error();
    auto branches = ws_->service->branches();
    if (!branches.ok()) return branches.error();
    const QString name = freeBranchName(branches.value(), stem);
    ws::ChangeRequest req;
    req.baseToken = head.token.str();
    req.kind = ws::gestureKind(head.envelope, song);
    req.proposed = std::move(envelope).take();
    req.reason = label.toStdString();
    req.listeningAids = ws::ListeningAids::Allowed;
    auto r = ws_->service->commitOnNewBranch(name.toStdString(), ws::BranchKind::Alternative, head.revision.id.str(), std::move(req), ws::Actor::user());
    if (!r.ok()) return r.error();
    const EditScope editing(editing_);
    emit changed();  // the lists of branches
    return name;
}

QList<StudioDocument::KeptEditOffer> StudioDocument::keptEdits() const {
    QList<KeptEditOffer> out;
    if (!ws_) return out;
    for (const auto& k : keptEdits_)
        out << KeptEditOffer{qs(k.edit.id), qs(ws::keptEditNames(k.edit)), qs(k.edit.reasonWords),
                             QDateTime::fromMSecsSinceEpoch(k.edit.created.ms), madeOn(k.edit, ws_->bridge->head())};
    return out;
}

bool StudioDocument::putBackKeptEdit(const QString& id, QString* message) {
    const auto it = std::find_if(keptEdits_.begin(), keptEdits_.end(), [&](const KeptFile& k) { return qs(k.edit.id) == id; });
    if (!ws_ || ws_->bridge->readOnly() || it == keptEdits_.end())
        return fail(QStringLiteral("ws.kept.unknown"), tr("These edits are not waiting any more."), message);
    const auto refused = [&](const Error& e) {
        const QString why = qs(ws::isRefusal(e) ? ws::refusalReason(e) : ws::personFaultText(e));
        return fail(qs(e.code), tr("The edits were not put back: %1. They are kept and offered again when this song is opened.").arg(why), message);
    };
    if (QString why; !flushKeeping(&why)) return fail(lastErrorCode_, why, message);  // the window's own edits first
    const ws::KeptEdit& edit = it->edit;
    const std::string names = ws::keptEditNames(edit);
    QString said;
    if (madeOn(edit, ws_->bridge->head())) {
        auto r = ws_->bridge->edit(edit.song, names);
        if (!r.ok() && r.error().code != "ws.bridge.noop") return refused(r.error());
        said = tr("The edits are back: %1.").arg(qs(names));
    } else {  // other versions came since then: they stay as they are
        auto base = ws_->service->snapshotAt(edit.baseRevision);
        if (!base.ok()) return refused(base.error());
        auto envelope = ws::envelopeWithScore(base->envelope, edit.song, "manual edit: " + names);
        if (!envelope.ok()) return refused(envelope.error());
        auto branches = ws_->service->branches();
        if (!branches.ok()) return refused(branches.error());
        const QString name = freeBranchName(branches.value(), tr("Unsaved edits %1").arg(QDateTime::fromMSecsSinceEpoch(edit.created.ms).toString(QStringLiteral("yyyy-MM-dd HH:mm"))));
        ws::ChangeRequest req;
        req.baseToken = base->token.str();
        req.kind = ws::gestureKind(base->envelope, edit.song);
        req.proposed = std::move(envelope).take();
        req.reason = names;
        req.listeningAids = ws::ListeningAids::Allowed;
        auto r = ws_->service->commitOnNewBranch(name.toStdString(), ws::BranchKind::Alternative, edit.baseRevision, std::move(req), ws::Actor::user());
        if (!r.ok()) return refused(r.error());
        said = tr("The edits are on the new branch %1. The song shown did not change; Edit > Switch branch... shows them.").arg(name);
    }
    (void)ws::removeKeptEdit(it->folder, edit.id);
    keptEdits_.erase(it);
    ok();
    EditScope editing(editing_);
    emit changed();
    if (message) *message = said;
    return true;
}

Status StudioDocument::saveKeptEditCopy(const QString& id, const QString& folder, QString* writtenPath) {
    for (const auto& k : keptEdits_) {
        if (qs(k.edit.id) != id) continue;
        auto r = ws::writeRecoveryCopy(folder.toStdString(), songForCopy(k.edit.song), ws::utcNow(), workspaceFolder().toStdString());
        if (!r.ok()) return r.error();
        if (writtenPath) *writtenPath = qs(r.value());
        return okStatus();
    }
    return Status::fail("ws.kept.unknown", "these edits are not waiting any more");
}

bool StudioDocument::discardKeptEdit(const QString& id) {
    const auto it = std::find_if(keptEdits_.begin(), keptEdits_.end(), [&](const KeptFile& k) { return qs(k.edit.id) == id; });
    if (it == keptEdits_.end() || !ws::removeKeptEdit(it->folder, it->edit.id).ok()) return false;
    keptEdits_.erase(it);
    return true;
}

}  // namespace mg::gui
