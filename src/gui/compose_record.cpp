#include "compose_record.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryFile>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <thread>

#include "compose_record_words.h"
#include "midigenesis/core/json.h"

namespace mg::gui {

namespace fs = std::filesystem;
namespace words = composewords;

namespace {
using State = ComposeRecord::State;
constexpr int kWaitMs = 5000;  // for the store, the record lock and the sign of life
constexpr int kWindowWaitMs = 250;  // MG-4878: for what the window does by the way
constexpr const char* kTold = "compose.interrupted_told";
constexpr const char* kInterrupted = "budget.interrupted";  // recoverInterrupted()
constexpr const char* kDecided = "compose.answer_decided";  // MG-4878
constexpr const char* kEndedEarly = "compose.ended_early";

fs::path pathOf(const QString& p) { return fs::path(p.toStdU16String()); }

// Nothing: it can't be said. A file that can't be looked at is never taken for one that isn't there.
std::optional<bool> isThere(const QString& path) {
    std::error_code ec;
    const auto type = fs::status(pathOf(path), ec).type();
    if (type == fs::file_type::not_found) return false;
    if (ec || type == fs::file_type::none) return std::nullopt;
    return true;
}

// The codes of the store, never its words (data-model.md).
State stateOf(const std::string& code, bool writing) {
    if (code == "ws.store.corrupt" || code == "ws.schema.version") return State::Damaged;
    if (code == "ws.schema.newer") return State::Newer;
    if (code == "ws.store.busy") return State::Busy;
    if (writing && (code == "ws.store.permission" || code == "ws.store.disk_full" || code == "ws.store.read_only")) return State::NotWritable;
    return State::Unavailable;
}

// The 12 hex digits at the end of a studio period, which name the folder of its sign of life; "" = another kind of label.
QString hexOf(const std::string& period) {
    static const QRegularExpression form(QStringLiteral("^studio .* ([0-9a-f]{12})$"));
    return form.match(QString::fromStdString(period)).captured(1);
}

bool isOpen(const ws::ProviderAttemptRecord& a) { return a.state == ws::AttemptState::Reserved || a.state == ws::AttemptState::Dispatched; }

Result<bool> hasEvent(ws::StoreReader& rd, const ws::ProviderAttemptId& id, const char* kind) {
    auto events = rd.eventsFor(id.str());
    if (!events.ok()) return events.error();
    return std::any_of(events->begin(), events->end(), [kind](const ws::EventRecord& e) { return e.kind == kind; });
}
Result<bool> wasTold(ws::StoreReader& rd, const ws::ProviderAttemptId& id) { return hasEvent(rd, id, kTold); }

Status addEvents(ws::WorkspaceStore& store, const std::vector<ws::ProviderAttemptId>& ids, const char* kind, const ws::Actor& actor) {
    if (ids.empty()) return okStatus();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    Json payload = Json::object();
    payload["actor"] = actor.label();
    const std::string text = payload.dump();
    for (const auto& one : ids) {
        auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        if (!id.ok()) return id.error();
        if (auto st = tx.value()->appendEvent(ws::EventRecord{id.value(), kind, one.str(), text, ws::utcNow()}); !st.ok()) return st;
    }
    return tx.value()->commit();
}

// MG-4878: the requests of a studio period to a model on this computer whose answer was there, or may have been, and wasn't decided.
bool isLocal(const ws::ProviderAttemptRecord& a) { return a.role == ComposeRecord::kLocalRole; }
Result<std::vector<ws::ProviderAttemptId>> undecidedLocal(ws::WorkspaceStore& store, const std::vector<ws::ProviderAttemptRecord>& rows) {
    std::vector<ws::ProviderAttemptId> out;
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    for (const auto& a : rows) {
        if (!isLocal(a) || (a.state != ws::AttemptState::Completed && a.state != ws::AttemptState::Uncertain)) continue;
        auto decided = hasEvent(*rd.value(), a.id, kDecided), found = hasEvent(*rd.value(), a.id, kEndedEarly);
        if (!decided.ok()) return decided.error();
        if (!found.ok()) return found.error();
        if (!decided.value() && !found.value()) out.push_back(a.id);
    }
    return out;
}

void oldestFirst(std::vector<ComposeRecord::Request>& all) {
    std::stable_sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.asked < b.asked; });
}

// Two studios may make the same folders at the same moment (the first free and the first paid request, MG-4878): QDir::mkpath then fails for
// one of them at each level that the other one makes first (compose-calls, then running). The next try finds that level in place, so it
// takes one more try than there are such levels; a real refusal fails every time.
bool madeFolder(const QString& dir) {
    for (int i = 0; i < 5; ++i)
        if (QDir().mkpath(dir) || QFileInfo(dir).isDir()) return true;
    return false;
}

void removeSignOfLife(const QString& dir) {
    QFile::remove(QDir(dir).filePath(QStringLiteral("workspace.lock")));
    QDir().rmdir(dir);
}
}  // namespace

ComposeRecord::ComposeRecord(const QString& libraryPath, const QString& period)
    : app_(QFileInfo(libraryPath).absolutePath()),
      folder_(QDir(app_).filePath(QStringLiteral("compose-calls"))),
      file_(QDir(folder_).filePath(QStringLiteral("calls.sqlite"))),
      sign_(QDir(app_).filePath(QStringLiteral("compose-calls-begun.txt"))),
      period_(period.toStdString()) {}

ComposeRecord::~ComposeRecord() {
    if (!signOfLife_) return;
    (void)signOfLife_->release();
    removeSignOfLife(runningFolder(period_));
}

QString ComposeRecord::runningFolder(const std::string& period) const { return QDir(folder_).filePath(QStringLiteral("running/") + hexOf(period)); }

Result<ComposeRecord::Store> ComposeRecord::openStore(bool readOnly, bool checkOnly, int waitMs) const {
    ws::SqliteOptions o;
    o.readOnly = readOnly;
    o.integrityCheckOnly = checkOnly;
    o.busyTimeoutMs = waitMs > 0 ? waitMs : kWaitMs;
    return ws::SqliteWorkspaceStore::open(file_.toStdString(), o);
}

Result<ComposeRecord::Lock> ComposeRecord::takeLock(const std::optional<std::string>& studio, int waitMs) const {
    const std::string dir = (studio ? runningFolder(*studio) : folder_).toStdString();
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
    for (;;) {
        auto taken = ws::ProjectLock::tryAcquire(dir, MIDIGENESIS_VERSION);
        if (!taken.ok()) return taken.error();
        if (taken->lock || std::chrono::steady_clock::now() >= end) return std::move(taken->lock);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

ComposeRecord::Look ComposeRecord::look() const {
    const auto sign = isThere(sign_), file = isThere(file_);
    if (!sign || !file) return {State::Unavailable, file_};
    const bool begun = *sign || entered_;
    if (!*file) return {begun ? State::Missing : State::FirstTime, file_};
    auto store = openStore(true);
    if (!store.ok()) {
        const std::string& code = store.error().code;
        // An older form: the first writing call brings it to the new one. Its rows can't be read yet, so it doesn't count as paid here: that
        // guess made the entry take an older record without periods for a missing one (olderRecordGoesOn). Once it has the new form, the
        // next look reads its rows and writes the sign where paid ones stand (ruling 596).
        if (code == "ws.store.read_only") return {State::Usable, file_, false, true};
        if (code != "ws.store.not_workspace") return {stateOf(code, false), file_};
        // A file without tables, or the database of another program: only the first one opens for a check.
        auto check = openStore(true, true);
        if (check.ok()) return {begun ? State::Damaged : State::FirstTime, file_};
        return {check.error().code == "ws.store.not_workspace" ? State::Damaged : stateOf(check.error().code, false), file_};
    }
    auto rd = store.value()->read();
    if (!rd.ok()) return {stateOf(rd.error().code, false), file_};
    auto periods = rd.value()->sessionBudgets();
    if (!periods.ok()) return {stateOf(periods.error().code, false), file_};
    if (periods->empty() && begun) return {State::Missing, file_};
    bool paid = false;
    for (const auto& p : periods.value()) {
        auto rows = rd.value()->providerAttempts(p.id);
        if (!rows.ok()) return {stateOf(rows.error().code, false), file_};
        paid = paid || std::any_of(rows->begin(), rows->end(), [](const auto& a) { return !isLocal(a); });
    }
    return {State::Usable, file_, paid};
}

namespace {
Error refusalOf(const ComposeRecord::Look& l) {
    const auto say = [](const char* code, const QString& text) { return Error{code, text.toStdString()}; };
    switch (l.state) {
        case State::Missing: return say("compose.record_missing", words::missing(l.about));
        case State::Damaged: return say("compose.record_unreadable", words::damaged(l.about));
        case State::Newer: return say("compose.record_newer", words::newer(l.about));
        case State::Busy: return say("compose.record_busy", words::busy(l.about));
        case State::NotWritable: return say("compose.record_unwritable", words::cannotWrite(l.about));
        default: return say("compose.record_unavailable", words::notNow(l.about));
    }
}
}  // namespace

Status ComposeRecord::ready() const {
    const Look now = look();
    if (now.state != State::FirstTime && now.state != State::Usable) return refusalOf(now);
    // The store itself is never opened as a plain file (MG-4167).
    QTemporaryFile probe(QDir(folder_).filePath(QStringLiteral("probe-XXXXXX")));
    const QFileInfo file(file_);
    if (!madeFolder(folder_) || !probe.open() || (file.exists() && !file.isWritable())) return refusalOf({State::NotWritable, folder_});
    return okStatus();
}

std::string ComposeRecord::lastRefusal() const {
    std::lock_guard lock(m_);
    return refusal_;
}

Error ComposeRecord::refuse(const Look& why) {
    Error e = refusalOf(why);
    refusal_ = e.message;
    return e;
}

// ---------------- the port ----------------

class ComposeRecord::Port final : public ws::ProviderBudgetPort {
public:
    Port(std::shared_ptr<ComposeRecord> record, ws::BudgetLimitValues recordOnly) : record_(std::move(record)), recordOnly_(std::move(recordOnly)) {}
    Result<ws::ProviderAttemptRecord> reserve(const ws::ReservationRequest& r) override { return record_->reserve(r, recordOnly_); }
    Result<ws::ProviderAttemptRecord> markDispatched(const ws::ProviderAttemptId& id) override { return record_->markDispatched(id); }
    Result<ws::ProviderAttemptRecord> settle(const ws::ProviderAttemptId& id, const ws::Settlement& s) override { return record_->settle(id, s); }

private:
    std::shared_ptr<ComposeRecord> record_;
    ws::BudgetLimitValues recordOnly_;
};

std::shared_ptr<ws::ProviderBudgetPort> ComposeRecord::port(ws::BudgetLimitValues recordOnly) {
    return std::make_shared<Port>(shared_from_this(), std::move(recordOnly));
}

// MG-4878: the model on this computer is asked in any case. A row that couldn't be entered, or that went meanwhile, goes on here alone.
class ComposeRecord::LocalPort final : public ws::ProviderBudgetPort {
public:
    LocalPort(std::shared_ptr<ComposeRecord> record, ws::BudgetLimitValues recordOnly, std::function<void(const QString&)> notNoted)
        : record_(std::move(record)), recordOnly_(std::move(recordOnly)), notNoted_(std::move(notNoted)) {}
    Result<ws::ProviderAttemptRecord> reserve(const ws::ReservationRequest& asked) override {
        // The chain names the asking role of the session (MG-833, "music_theorist" and others); in this record every row of this port
        // is a free one, so it stands under kLocalRole, else it counted as paid (ruling 596).
        ws::ReservationRequest r = asked;
        r.role = kLocalRole;
        const std::string refusal = record_->lastRefusal();
        auto row = record_->reserve(r, recordOnly_);
        if (!row.ok()) {
            record_->putRefusalBack(refusal);  // that text is about Compose with Claude
            auto id = ws::processIdGenerator().next<ws::IdKind::ProviderAttempt>();
            if (!id.ok()) return id.error();
            tell();
            ws::ProviderAttemptRecord alone;
            alone.id = id.value();
            alone.role = r.role;
            alone.providerProfile = r.providerProfile;
            alone.model = r.model;
            alone.createdAt = alone.updatedAt = ws::utcNow();
            row = std::move(alone);
        }
        std::lock_guard lock(m_);
        last_ = row.value();
        return row;
    }
    Result<ws::ProviderAttemptRecord> markDispatched(const ws::ProviderAttemptId& id) override {
        return orAlone(id, ws::AttemptState::Dispatched, [&] { return record_->markDispatched(id); });
    }
    Result<ws::ProviderAttemptRecord> settle(const ws::ProviderAttemptId& id, const ws::Settlement& s) override {
        return orAlone(id, ws::AttemptState::Completed, [&] { return record_->settle(id, s); });
    }

private:
    template <class Step>
    Result<ws::ProviderAttemptRecord> orAlone(const ws::ProviderAttemptId& id, ws::AttemptState state, const Step& step) {
        ws::ProviderAttemptRecord mine;
        {
            std::lock_guard lock(m_);
            if (!last_ || last_->id != id) return step();
            mine = *last_;
        }
        if (mine.sessionBudget != ws::BudgetId{}) {  // it stands in the record
            const std::string refusal = record_->lastRefusal();
            auto row = step();
            if (row.ok() || row.error().code == "ws.budget.state") return row;
            record_->putRefusalBack(refusal);
            tell();
        }
        mine.state = state;
        mine.dispatched = true;
        return mine;
    }
    void tell() {
        if (!record_->localToldOnce_.exchange(true) && notNoted_) notNoted_(record_->file());
    }
    std::shared_ptr<ComposeRecord> record_;
    ws::BudgetLimitValues recordOnly_;
    std::function<void(const QString&)> notNoted_;
    std::mutex m_;
    std::optional<ws::ProviderAttemptRecord> last_;
};

std::shared_ptr<ws::ProviderBudgetPort> ComposeRecord::localPort(ws::BudgetLimitValues recordOnly, std::function<void(const QString&)> notNoted) {
    return std::make_shared<LocalPort>(shared_from_this(), std::move(recordOnly), std::move(notNoted));
}

void ComposeRecord::putRefusalBack(const std::string& text) {
    std::lock_guard lock(m_);
    refusal_ = text;
}

void ComposeRecord::noteAnswersDecided() {
    if (!localWaits_) return;
    std::lock_guard lock(m_);
    localWaits_ = false;  // a failure isn't tried again: the next start then names an answer that isn't lost, never the other way round
    if (look().state != State::Usable) return;
    auto store = openStore(false, false, kWindowWaitMs);
    if (!store.ok()) return;
    auto rows = ws::ProviderBudgetLedger(*store.value()).attempts(period_);
    if (!rows.ok()) return;
    if (auto ids = undecidedLocal(*store.value(), rows.value()); ids.ok()) (void)addEvents(*store.value(), ids.value(), kDecided, ws::Actor::user());
}

std::optional<ComposeRecord::Request> ComposeRecord::lastLocal() const {
    if (look().state != State::Usable) return std::nullopt;
    auto store = openStore(true, false, kWindowWaitMs);
    if (!store.ok()) return std::nullopt;
    auto rd = store.value()->read();
    if (!rd.ok()) return std::nullopt;
    auto periods = rd.value()->sessionBudgets();
    if (!periods.ok()) return std::nullopt;
    std::optional<Request> last;
    for (const auto& p : periods.value()) {
        auto rows = rd.value()->providerAttempts(p.id);
        if (!rows.ok()) return std::nullopt;
        for (const auto& a : rows.value())
            if (isLocal(a) && a.dispatched && (!last || last->asked < a.createdAt)) last = Request{a.id, a.model, a.createdAt};
    }
    return last;
}

std::optional<ComposeRecord::Look> ComposeRecord::holdSignOfLife() {
    if (signOfLife_) return std::nullopt;
    const QString dir = runningFolder(period_);
    if (!madeFolder(dir)) return Look{State::NotWritable, dir};
    auto taken = takeLock(period_, kWaitMs);
    if (!taken.ok()) return Look{State::NotWritable, dir};
    if (!taken.value()) return Look{State::Busy, file_};
    signOfLife_ = std::move(taken).take();
    return std::nullopt;
}

std::optional<ComposeRecord::Look> ComposeRecord::takeRecordLock(Lock& lock) const {
    if (!madeFolder(folder_)) return Look{State::NotWritable, folder_};
    auto taken = takeLock(std::nullopt, kWaitMs);
    if (!taken.ok()) return Look{State::NotWritable, folder_};
    if (!taken.value()) return Look{State::Busy, file_};
    lock = std::move(taken).take();
    return std::nullopt;
}

std::optional<ComposeRecord::Look> ComposeRecord::writeSign() const {
    if (QFileInfo::exists(sign_)) return std::nullopt;
    QSaveFile f(sign_);
    const QByteArray text = words::signSentence().toUtf8() + '\n';
    if (f.open(QIODevice::WriteOnly) && f.write(text) == text.size() && f.commit()) return std::nullopt;
    return Look{State::NotWritable, app_};
}

// Ruling 596: the sign speaks of requests that may cost. Where such rows stand without it (an older program, or a deleted sign), it is made again.
void ComposeRecord::keepSign(const Look& now) {
    if (!now.paid) return;
    entered_ = true;  // also when the sign can't be written: this window has seen them
    (void)writeSign();
}

// Lock, store, period, sign, row: whatever ends the studio in between, a request on its way always has its row.
Result<ws::ProviderAttemptRecord> ComposeRecord::reserve(ws::ReservationRequest request, const ws::BudgetLimitValues& recordOnly) {
    std::lock_guard lock(m_);
    if (const auto no = holdSignOfLife()) return refuse(*no);
    Look now = look();
    std::unique_ptr<ws::ProjectLock> begins;
    if (now.state == State::FirstTime) {  // one studio begins it; another one may have done so while this one waited
        if (const auto no = takeRecordLock(begins)) return refuse(*no);
        now = look();
    } else if (now.state != State::Usable || now.older) {  // maybe a record that another studio is making now: look again once it is made
        if (!takeRecordLock(begins)) now = look();  // without the lock, the first look answers as before
    }
    if (now.state != State::Usable && now.state != State::FirstTime) return refuse(now);
    keepSign(now);
    request.sessionLabel = period_;
    auto entered = enter(request, recordOnly);
    if (!entered.ok()) return entered;
    if (isLocal(entered.value())) {
        localWaits_ = true;
    } else {
        entered_ = true;
        refusal_.clear();
    }
    return entered;
}

Result<ws::ProviderAttemptRecord> ComposeRecord::enter(const ws::ReservationRequest& request, const ws::BudgetLimitValues& recordOnly) {
    const auto failed = [this](const std::string& code) {
        const State s = stateOf(code, true);
        return refuse({s, s == State::NotWritable ? folder_ : file_});
    };
    auto store = openStore(false);
    if (!store.ok()) return failed(store.error().code);
    if (entered_ || QFileInfo::exists(sign_)) {  // the file went between the look and the open, which then made an empty one
        auto rd = store.value()->read();
        if (!rd.ok()) return failed(rd.error().code);
        auto periods = rd.value()->sessionBudgets();
        if (!periods.ok()) return failed(periods.error().code);
        if (periods->empty()) return refuse({State::Missing, file_});
    }
    ws::ProviderBudgetLedger ledger(*store.value());
    if (auto period = ledger.openSession(period_, recordOnly); !period.ok()) return failed(period.error().code);  // each time: the record may be a new one
    if (request.role != kLocalRole)  // a free row leaves no sign, so without a paid one a deleted record is a first time again (ruling 596)
        if (const auto no = writeSign()) return refuse(*no);
    auto row = ledger.reserve(request);
    if (row.ok()) return row;
    if (row.error().code.rfind("ws.budget.", 0) != 0) return failed(row.error().code);
    refusal_ = row.error().message;  // a limit, in the ledger's words
    return row;
}

Result<ws::ProviderAttemptRecord> ComposeRecord::markDispatched(const ws::ProviderAttemptId& id) {
    std::lock_guard lock(m_);
    if (const Look now = look(); now.state != State::Usable) return refuse(now);
    auto store = openStore(false);
    auto row = store.ok() ? ws::ProviderBudgetLedger(*store.value()).markDispatched(id) : Result<ws::ProviderAttemptRecord>(store.error());
    if (row.ok()) return row;
    const std::string& code = row.error().code;
    if (code == "ws.budget.attempt") return refuse({State::Busy, file_});  // another studio replaced the record since the reservation
    const State s = stateOf(code, true);
    return refuse({s, s == State::NotWritable ? folder_ : file_});
}

Result<ws::ProviderAttemptRecord> ComposeRecord::settle(const ws::ProviderAttemptId& id, const ws::Settlement& s) {
    std::lock_guard lock(m_);
    const Look now = look();
    auto row = [&]() -> Result<ws::ProviderAttemptRecord> {
        if (now.state != State::Usable) return refusalOf(now);  // never makes a new store
        auto store = openStore(false);
        if (!store.ok()) return store.error();
        return ws::ProviderBudgetLedger(*store.value()).settle(id, s);
    }();
    // A request that wasn't sent keeps the reason why; one that is settled already needs nothing.
    if (!row.ok() && s.outcome != ws::SettleOutcome::FailedUnsent && row.error().code != "ws.budget.state")
        refusal_ = words::useNotEntered(file_, row.error().code == "ws.budget.attempt").toStdString();
    return row;
}

// ---------------- requests without a recorded end ----------------

ComposeRecord::Requests ComposeRecord::unfinished() {
    std::lock_guard lock(m_);
    Requests out;
    out.record = look();
    if (out.record.state != State::Usable) return out;
    keepSign(out.record);
    const auto failed = [&](const std::string& code) {
        const State s = stateOf(code, true);
        out.record = {s, s == State::NotWritable ? folder_ : file_};
        out.all.clear();
        out.local.clear();
        return out;
    };
    auto store = openStore(false);
    if (!store.ok()) return failed(store.error().code);
    ws::ProviderBudgetLedger ledger(*store.value());
    std::vector<ws::ProviderBudgetRecord> periods;
    {
        auto rd = store.value()->read();
        if (!rd.ok()) return failed(rd.error().code);
        auto all = rd.value()->sessionBudgets();
        if (!all.ok()) return failed(all.error().code);
        periods = std::move(all).take();
    }
    for (const auto& p : periods) {
        if (hexOf(p.sessionLabel).isEmpty() || p.sessionLabel == period_) continue;
        auto rows = ledger.attempts(p.sessionLabel);
        if (!rows.ok()) return failed(rows.error().code);
        const QString dir = runningFolder(p.sessionLabel);
        // MG-4878: the folder goes at a normal end, so where it is there, answers may have been undecided.
        const bool endedEarly = QFileInfo::exists(dir) && std::any_of(rows->begin(), rows->end(), isLocal);
        if (!endedEarly && std::none_of(rows->begin(), rows->end(), isOpen)) continue;
        // A studio that is running holds its lock. A lock that can't be tried counts as held.
        if (!madeFolder(dir)) continue;
        auto ended = takeLock(p.sessionLabel, 0);
        if (!ended.ok() || !ended.value()) continue;
        rows = ledger.attempts(p.sessionLabel);  // again: that studio may have ended in order since
        if (!rows.ok()) return failed(rows.error().code);
        for (const auto& a : rows.value()) {
            if (a.state != ws::AttemptState::Reserved) continue;  // never marked, so never sent
            ws::Settlement unsent;
            unsent.outcome = ws::SettleOutcome::FailedUnsent;
            unsent.failureCode = kInterrupted;
            if (auto st = ledger.settle(a.id, unsent); !st.ok()) return failed(st.error().code);
        }
        if (auto n = ledger.recoverInterrupted(p.sessionLabel); !n.ok()) return failed(n.error().code);
        if (rows = ledger.attempts(p.sessionLabel); !rows.ok()) return failed(rows.error().code);
        auto undecided = undecidedLocal(*store.value(), rows.value());
        if (!undecided.ok()) return failed(undecided.error().code);
        if (auto st = addEvents(*store.value(), undecided.value(), kEndedEarly, ws::Actor::system()); !st.ok()) return failed(st.error().code);
        (void)ended.value()->release();
        removeSignOfLife(dir);
    }
    auto rd = store.value()->read();
    if (!rd.ok()) return failed(rd.error().code);
    for (const auto& p : periods) {
        auto rows = rd.value()->providerAttempts(p.id);
        if (!rows.ok()) return failed(rows.error().code);
        for (const auto& a : rows.value()) {
            if (isLocal(a)) {
                auto early = hasEvent(*rd.value(), a.id, kEndedEarly);
                if (!early.ok()) return failed(early.error().code);
                if (!early.value()) continue;
            } else if (a.state != ws::AttemptState::Uncertain || a.failureCode != kInterrupted) {
                continue;
            }
            auto known = wasTold(*rd.value(), a.id);
            if (!known.ok()) return failed(known.error().code);
            if (!known.value()) (isLocal(a) ? out.local : out.all).push_back({a.id, a.model, a.createdAt});
        }
    }
    oldestFirst(out.all);
    oldestFirst(out.local);
    out.complete = true;
    return out;
}

Status ComposeRecord::told(const std::vector<Request>& shown) {
    std::lock_guard lock(m_);
    if (const Look now = look(); now.state != State::Usable) return refusalOf(now);
    auto store = openStore(false);
    if (!store.ok()) return store.error();
    std::vector<ws::ProviderAttemptId> ids;
    for (const Request& r : shown) ids.push_back(r.id);
    return addEvents(*store.value(), ids, kTold, ws::Actor::user());
}

ComposeRecord::Requests ComposeRecord::openRequests() const {
    Requests out;
    out.record = look();
    auto store = openStore(true);
    if (!store.ok()) return out;
    auto rd = store.value()->read();
    if (!rd.ok()) return out;
    auto periods = rd.value()->sessionBudgets();
    if (!periods.ok()) return out;
    out.complete = !periods->empty();
    for (const auto& p : periods.value()) {  // each period for itself, so that a damaged one hides no other
        auto rows = rd.value()->providerAttempts(p.id);
        if (!rows.ok()) {
            out.complete = false;
            continue;
        }
        for (const auto& a : rows.value()) {
            if (isLocal(a) || (a.state != ws::AttemptState::Dispatched && a.state != ws::AttemptState::Uncertain)) continue;
            auto known = wasTold(*rd.value(), a.id);
            if (!known.ok()) out.complete = false;
            if (!known.ok() || !known.value()) out.all.push_back({a.id, a.model, a.createdAt});
        }
    }
    oldestFirst(out.all);
    return out;
}

// ---------------- Start a new count ----------------

ComposeRecord::NewCount ComposeRecord::startNewCount(bool replace, const std::string& currency) {
    std::lock_guard lock(m_);
    switch (look().state) {
        case State::Usable: return restart(currency);
        case State::FirstTime: return {NewCount::Kind::Started, ws::utcNow()};  // there is nothing to start again
        case State::Missing:
        case State::Damaged: return replace ? replaceRecord(currency) : NewCount{NewCount::Kind::NeedsYes};
        case State::Newer: return {NewCount::Kind::WindowOnly, ws::utcNow()};
        default: return {NewCount::Kind::Refused};
    }
}

ComposeRecord::NewCount ComposeRecord::restart(const std::string& currency) {
    ws::BudgetLimitValues recordOnly;
    recordOnly.currency = currency;
    const bool paid = look().paid;
    auto store = openStore(false);
    if (!store.ok()) return {NewCount::Kind::Refused};
    ws::ProviderBudgetLedger ledger(*store.value());
    if (!ledger.openSession(period_, recordOnly).ok() || (paid && writeSign())) return {NewCount::Kind::Refused};
    const ws::UtcTime at = ws::utcNow();
    if (!ledger.startNewSongCount(period_, ws::Actor::user()).ok()) return {NewCount::Kind::Refused};
    return {NewCount::Kind::Started, at};
}

ComposeRecord::NewCount ComposeRecord::replaceRecord(const std::string& currency) {
    std::unique_ptr<ws::ProjectLock> replaces;
    if (takeRecordLock(replaces)) return {NewCount::Kind::Refused};
    switch (look().state) {  // again: another studio may have replaced it, or the person put a good copy back
        case State::Missing:
        case State::Damaged: break;
        case State::Usable: return restart(currency);
        case State::Newer: return {NewCount::Kind::WindowOnly, ws::utcNow()};
        default: return {NewCount::Kind::Refused};
    }
    if (writeSign()) return {NewCount::Kind::Refused};  // first, so that a stop from here on is never taken for a first time
    // The file and its two side files change their names as one step.
    const std::string t = ws::formatUtc(ws::utcNow());  // 2026-12-28T09:00:00.000Z
    const QString stamp = QString::fromStdString(t).remove(QLatin1Char('-')).remove(QLatin1Char(':')).remove(QLatin1Char('.'));
    std::vector<std::pair<fs::path, fs::path>> renamed;
    for (const char* side : {"", "-wal", "-shm"}) {
        const fs::path from = pathOf(file_ + QLatin1String(side)), to = pathOf(file_ + QStringLiteral(".damaged-") + stamp + QLatin1String(side));
        std::error_code ec;
        if (!fs::is_regular_file(from, ec)) continue;
        fs::rename(from, to, ec);
        if (!ec) {
            renamed.emplace_back(from, to);
            continue;
        }
        bool back = true;
        for (auto it = renamed.rbegin(); it != renamed.rend(); ++it) {
            fs::rename(it->second, it->first, ec);
            back = back && !ec;
        }
        if (back) return {NewCount::Kind::NotRenamed};
        return {NewCount::Kind::NotWritten, {}, true};  // part of it stays put aside, and the record is missing
    }
    if (const NewCount begun = restart(currency); begun.kind == NewCount::Kind::Started) return begun;
    for (const char* side : {"", "-wal", "-shm"}) {  // what this step made and could not finish; it holds no entry
        std::error_code ec;
        if (const fs::path made = pathOf(file_ + QLatin1String(side)); fs::is_regular_file(made, ec)) fs::remove(made, ec);
    }
    return {NewCount::Kind::NotWritten, {}, !renamed.empty()};
}

}  // namespace mg::gui
