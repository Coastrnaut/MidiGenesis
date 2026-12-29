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
constexpr const char* kTold = "compose.interrupted_told";
constexpr const char* kInterrupted = "budget.interrupted";  // recoverInterrupted()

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

Result<std::unique_ptr<ws::SqliteWorkspaceStore>> openStore(const QString& file, bool readOnly, bool checkOnly = false) {
    ws::SqliteOptions o;
    o.readOnly = readOnly;
    o.integrityCheckOnly = checkOnly;
    o.busyTimeoutMs = kWaitMs;
    return ws::SqliteWorkspaceStore::open(file.toStdString(), o);
}

// The lock in `dir`, tried for `waitMs`. No lock: held by another one. An error: the folder or its lock file can't be used.
Result<std::unique_ptr<ws::ProjectLock>> takeLock(const QString& dir, int waitMs) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
    for (;;) {
        auto taken = ws::ProjectLock::tryAcquire(dir.toStdString(), MIDIGENESIS_VERSION);
        if (!taken.ok()) return taken.error();
        if (taken->lock || std::chrono::steady_clock::now() >= end) return std::move(taken->lock);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// The 12 hex digits at the end of a studio period, which name the folder of its sign of life; "" = another kind of label.
QString hexOf(const std::string& period) {
    static const QRegularExpression form(QStringLiteral("^studio .* ([0-9a-f]{12})$"));
    return form.match(QString::fromStdString(period)).captured(1);
}

bool isOpen(const ws::ProviderAttemptRecord& a) { return a.state == ws::AttemptState::Reserved || a.state == ws::AttemptState::Dispatched; }

Result<bool> wasTold(ws::StoreReader& rd, const ws::ProviderAttemptId& id) {
    auto events = rd.eventsFor(id.str());
    if (!events.ok()) return events.error();
    return std::any_of(events->begin(), events->end(), [](const ws::EventRecord& e) { return e.kind == kTold; });
}

void oldestFirst(std::vector<ComposeRecord::Request>& all) {
    std::stable_sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.asked < b.asked; });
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
    removeSignOfLife(runningFolder(hexOf(period_)));
}

QString ComposeRecord::runningFolder(const QString& hex) const { return QDir(folder_).filePath(QStringLiteral("running/") + hex); }

ComposeRecord::Look ComposeRecord::look() const {
    const auto sign = isThere(sign_), file = isThere(file_);
    if (!sign || !file) return {State::Unavailable, file_};
    const bool begun = *sign || entered_;
    if (!*file) return {begun ? State::Missing : State::FirstTime, file_};
    auto store = openStore(file_, true);
    if (!store.ok()) {
        const std::string& code = store.error().code;
        if (code == "ws.store.read_only") return {State::Usable, file_};  // an older form: the first writing call brings it to the new one
        if (code != "ws.store.not_workspace") return {stateOf(code, false), file_};
        // A file without tables, or the database of another program: only the first one opens for a check.
        auto check = openStore(file_, true, true);
        if (check.ok()) return {begun ? State::Damaged : State::FirstTime, file_};
        return {check.error().code == "ws.store.not_workspace" ? State::Damaged : stateOf(check.error().code, false), file_};
    }
    auto rd = store.value()->read();
    if (!rd.ok()) return {stateOf(rd.error().code, false), file_};
    auto periods = rd.value()->sessionBudgets();
    if (!periods.ok()) return {stateOf(periods.error().code, false), file_};
    if (periods->empty() && begun) return {State::Missing, file_};
    for (const auto& p : periods.value())
        if (auto rows = rd.value()->providerAttempts(p.id); !rows.ok()) return {stateOf(rows.error().code, false), file_};
    return {State::Usable, file_};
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
    if (!QDir().mkpath(folder_) || !probe.open() || (file.exists() && !file.isWritable())) return refusalOf({State::NotWritable, folder_});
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

std::optional<ComposeRecord::Look> ComposeRecord::holdSignOfLife() {
    if (signOfLife_) return std::nullopt;
    const QString dir = runningFolder(hexOf(period_));
    if (!QDir().mkpath(dir)) return Look{State::NotWritable, dir};
    auto taken = takeLock(dir, kWaitMs);
    if (!taken.ok()) return Look{State::NotWritable, dir};
    if (!taken.value()) return Look{State::Busy, file_};
    signOfLife_ = std::move(taken).take();
    return std::nullopt;
}

std::optional<ComposeRecord::Look> ComposeRecord::takeRecordLock(std::unique_ptr<ws::ProjectLock>& lock) const {
    if (!QDir().mkpath(folder_)) return Look{State::NotWritable, folder_};
    auto taken = takeLock(folder_, kWaitMs);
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

// Lock, store, period, sign, row: whatever ends the studio in between, a request on its way always has its row.
Result<ws::ProviderAttemptRecord> ComposeRecord::reserve(ws::ReservationRequest request, const ws::BudgetLimitValues& recordOnly) {
    std::lock_guard lock(m_);
    if (const auto no = holdSignOfLife()) return refuse(*no);
    Look now = look();
    std::unique_ptr<ws::ProjectLock> begins;
    if (now.state == State::FirstTime) {  // one studio begins it; another one may have done so while this one waited
        if (const auto no = takeRecordLock(begins)) return refuse(*no);
        now = look();
    }
    if (now.state != State::Usable && now.state != State::FirstTime) return refuse(now);
    request.sessionLabel = period_;
    auto entered = enter(request, recordOnly);
    if (!entered.ok()) return entered;
    entered_ = true;
    refusal_.clear();
    return entered;
}

Result<ws::ProviderAttemptRecord> ComposeRecord::enter(const ws::ReservationRequest& request, const ws::BudgetLimitValues& recordOnly) {
    const auto failed = [this](const std::string& code) {
        const State s = stateOf(code, true);
        return refuse({s, s == State::NotWritable ? folder_ : file_});
    };
    auto store = openStore(file_, false);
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
    auto store = openStore(file_, false);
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
        auto store = openStore(file_, false);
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
    const auto failed = [&](const std::string& code) {
        const State s = stateOf(code, true);
        out.record = {s, s == State::NotWritable ? folder_ : file_};
        out.all.clear();
        return out;
    };
    auto store = openStore(file_, false);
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
        const QString hex = hexOf(p.sessionLabel);
        if (hex.isEmpty() || p.sessionLabel == period_) continue;
        auto rows = ledger.attempts(p.sessionLabel);
        if (!rows.ok()) return failed(rows.error().code);
        if (std::none_of(rows->begin(), rows->end(), isOpen)) continue;
        // A studio that is running holds its lock. A lock that can't be tried counts as held.
        const QString dir = runningFolder(hex);
        if (!QDir().mkpath(dir)) continue;
        auto ended = takeLock(dir, 0);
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
        (void)ended.value()->release();
        removeSignOfLife(dir);
    }
    auto rd = store.value()->read();
    if (!rd.ok()) return failed(rd.error().code);
    for (const auto& p : periods) {
        auto rows = rd.value()->providerAttempts(p.id);
        if (!rows.ok()) return failed(rows.error().code);
        for (const auto& a : rows.value()) {
            if (a.state != ws::AttemptState::Uncertain || a.failureCode != kInterrupted) continue;
            auto known = wasTold(*rd.value(), a.id);
            if (!known.ok()) return failed(known.error().code);
            if (!known.value()) out.all.push_back({a.id, a.model, a.createdAt});
        }
    }
    oldestFirst(out.all);
    out.complete = true;
    return out;
}

Status ComposeRecord::told(const std::vector<Request>& shown) {
    std::lock_guard lock(m_);
    if (const Look now = look(); now.state != State::Usable) return refusalOf(now);
    auto store = openStore(file_, false);
    if (!store.ok()) return store.error();
    auto tx = store.value()->write();
    if (!tx.ok()) return tx.error();
    Json payload = Json::object();
    payload["actor"] = ws::Actor::user().label();
    const std::string text = payload.dump();
    for (const Request& r : shown) {
        auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        if (!id.ok()) return id.error();
        if (auto st = tx.value()->appendEvent(ws::EventRecord{id.value(), kTold, r.id.str(), text, ws::utcNow()}); !st.ok()) return st;
    }
    return tx.value()->commit();
}

ComposeRecord::Requests ComposeRecord::openRequests() const {
    Requests out;
    out.record = look();
    auto store = openStore(file_, true);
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
            if (a.state != ws::AttemptState::Dispatched && a.state != ws::AttemptState::Uncertain) continue;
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
    auto store = openStore(file_, false);
    if (!store.ok()) return {NewCount::Kind::Refused};
    ws::ProviderBudgetLedger ledger(*store.value());
    if (!ledger.openSession(period_, recordOnly).ok() || writeSign()) return {NewCount::Kind::Refused};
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
