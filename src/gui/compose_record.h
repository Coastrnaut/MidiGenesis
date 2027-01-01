#pragma once
// MG-5309: the record of the Compose requests with Claude of songs without a song folder. Contract:
// specs/5309-mg-5309-compose-without-folder-call-record/contracts/compose-record.md. The file is a workspace store, so its rows, limits
// and recovery are those of a song's record (MG-833, MG-4650); no text of a request or an answer is in it. Files, all in the folder of the library:
//   compose-calls/calls.sqlite                      the record, for all windows of all studios
//   compose-calls/workspace.lock                    held while the record is begun or replaced
//   compose-calls/running/<12 hex>/workspace.lock   a window that is running
//   compose-calls-begun.txt                         there were entries that may cost, so a record that is gone or empty isn't a first time
// Every call opens its own connection and may come from any thread. Nothing here sends anything.
// MG-4878: the requests of the composer session to a model on this computer stand in it too (kLocalRole). They cost nothing, so they never
// wait for the record; after a crash the next start says that an answer may have been lost.
#include <QString>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::gui {

class ComposeRecord : public std::enable_shared_from_this<ComposeRecord> {
public:
    // The table in data-model.md. Damaged is a closed list; an error that isn't on it is Unavailable.
    enum class State { FirstTime, Usable, Missing, Damaged, Newer, Busy, NotWritable, Unavailable };
    struct Look {
        State state = State::Unavailable;
        QString about;  // the file; the folder that can't be written for NotWritable
        bool paid = false;  // Usable only: a request that may cost stands in it
        bool older = false;  // Usable only: an older form, or a record that another studio is making at this moment
    };
    struct Request {
        ws::ProviderAttemptId id;
        std::string model;
        ws::UtcTime asked;
    };
    struct Requests {
        Look record;
        std::vector<Request> all;    // the oldest first
        std::vector<Request> local;  // MG-4878: of kLocalRole, never in `all`; only from unfinished()
        bool complete = false;     // the whole record could be read
    };
    struct NewCount {
        enum class Kind { Started, NeedsYes, WindowOnly, Refused, NotRenamed, NotWritten } kind = Kind::Refused;
        ws::UtcTime at{};
        bool damagedKept = false;
    };

    ComposeRecord(const QString& libraryPath, const QString& period);  // period: MainWindow::spendPeriod()
    ~ComposeRecord();  // the window and its last job have ended: gives the sign of life back
    ComposeRecord(const ComposeRecord&) = delete;
    ComposeRecord& operator=(const ComposeRecord&) = delete;

    const QString& file() const { return file_; }
    Look look() const;     // reads only
    Status ready() const;  // Ok when a request could be entered now; otherwise compose.record_* with the sentence for the person
    // For ProviderChainOptions::persistentBudget. The port and the window own this record together.
    std::shared_ptr<ws::ProviderBudgetPort> port(ws::BudgetLimitValues recordOnly);
    // MG-4878: the same for a request that must go in any case. What can't be entered is told once (`notNoted`, from any thread, with the
    // place that is in the way), and the caller gets a row that stands nowhere.
    static constexpr const char* kLocalRole = "composer_session";
    std::shared_ptr<ws::ProviderBudgetPort> localPort(ws::BudgetLimitValues recordOnly, std::function<void(const QString&)> notNoted);
    // No answer of this window waits for a decision any more, so none can be lost.
    void noteAnswersDecided();
    std::optional<Request> lastLocal() const;  // the newest one of all studios; nothing also when the record can't be read
    std::string lastRefusal() const;  // why this window's last entry failed; "" after an entry

    // The start of the studio: settles what studios that have ended left open, and lists what the person hasn't been told.
    Requests unfinished();
    Status told(const std::vector<Request>& shown);
    Requests openRequests() const;  // for the question before a replacement; changes nothing

    // By the person only. `replace`: the person said yes to a new record in place of a missing or damaged one.
    NewCount startNewCount(bool replace, const std::string& currency);

private:
    class Port;
    class LocalPort;
    using Store = std::unique_ptr<ws::SqliteWorkspaceStore>;
    using Lock = std::unique_ptr<ws::ProjectLock>;
    // The only two places here that open a store or take a lock (rule workspace-open-hosts-only). Neither takes a path, so no song can be opened.
    Result<Store> openStore(bool readOnly, bool checkOnly = false, int waitMs = 0) const;  // file_, always; 0 = 5 s
    // Tried for `waitMs`: the record's lock, or with `studio`, the period of a studio, that studio's sign of life. No lock: held by another
    // one. An error: the folder or its lock file can't be used.
    Result<Lock> takeLock(const std::optional<std::string>& studio, int waitMs) const;
    Result<ws::ProviderAttemptRecord> reserve(ws::ReservationRequest request, const ws::BudgetLimitValues& recordOnly);
    Result<ws::ProviderAttemptRecord> markDispatched(const ws::ProviderAttemptId& id);
    Result<ws::ProviderAttemptRecord> settle(const ws::ProviderAttemptId& id, const ws::Settlement& s);

    void putRefusalBack(const std::string& text);
    std::optional<Look> holdSignOfLife();  // nothing = held
    std::optional<Look> takeRecordLock(Lock& lock) const;
    Result<ws::ProviderAttemptRecord> enter(const ws::ReservationRequest& request, const ws::BudgetLimitValues& recordOnly);
    std::optional<Look> writeSign() const;
    void keepSign(const Look& now);
    NewCount restart(const std::string& currency);
    NewCount replaceRecord(const std::string& currency);
    Error refuse(const Look& why);
    QString runningFolder(const std::string& period) const;  // named by the 12 hex digits at the end of the period, and by nothing else of it

    const QString app_, folder_, file_, sign_;
    const std::string period_;
    std::atomic<bool> localWaits_{false};  // MG-4878: a local request was entered since the last noteAnswersDecided()
    std::atomic<bool> localToldOnce_{false};
    std::atomic<bool> entered_{false};  // this window made or saw an entry that may cost, so the record can't be new any more
    mutable std::mutex m_;              // the members below, and one write at a time
    std::unique_ptr<ws::ProjectLock> signOfLife_;
    std::string refusal_;
};

}  // namespace mg::gui
