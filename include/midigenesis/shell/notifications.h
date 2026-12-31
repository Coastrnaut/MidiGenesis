#pragma once
// Studio 2.0 progress and notifications (MG-400). Qt-free, network-free (mg_core).
// Contract: specs/400-mg-400-progress-and-notifications/contracts/notifications-contract.md.
//
// A bounded, in-memory list of notices (view data only; never saved in a song, workspace or settings). Routine notices
// (Info, Success) are never sticky and never shown as a banner; errors are sticky until their source resolves them or
// the person dismisses them. Posting a key that exists coalesces (count + 1, texts replaced, unresolved again). Error
// notices follow the MG-313 trust language: what happened, what is safe, what is not saved, what to do. Job summaries
// count actual job states; there is no percentage or time estimate.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

inline constexpr std::size_t kMaxNotices = 200;

enum class Severity : std::uint8_t { Info, Success, Warning, Error };
std::string_view severityId(Severity s);  // info | success | warning | error
enum class NoticeSource : std::uint8_t { Status, Job, Save, Export, Provider };
std::string_view noticeSourceId(NoticeSource s);  // status | job | save | export | provider

struct NoticeAction {
    std::string id;     // e.g. "retrySave", "openJobs"
    std::string label;  // e.g. "Retry save"
    bool operator==(const NoticeAction&) const = default;
};

struct Notice {
    std::uint64_t id = 0;  // assigned by the center
    std::string key;       // coalescing key ("save", "job:7", "status:<text>")
    Severity severity = Severity::Info;
    NoticeSource source = NoticeSource::Status;
    std::string title, happened, safe, notSaved, details;
    std::vector<NoticeAction> actions;
    std::uint64_t count = 1;
    bool sticky = false;  // Error by default (set by post())
    bool resolved = false;
    std::int64_t timeMs = 0;
};

class NotificationCenter {
public:
    using Listener = std::function<void()>;
    // Coalesces by key; Error notices become sticky. Returns the notice id.
    std::uint64_t post(Notice n);
    // MG-3935: the same place in the list for a corrected text: like post(), but not counted as a repetition.
    std::uint64_t replace(Notice n);
    bool resolve(std::string_view key);    // marks the unresolved notice with `key` resolved; false when none
    bool dismiss(std::uint64_t id);        // the person's dismissal: resolved (kept in history)
    std::optional<Notice> banner() const;  // most severe unresolved notice >= Warning; newest wins ties
    const std::vector<Notice>& notices() const { return notices_; }  // newest first
    const Notice* find(std::string_view key) const;
    std::size_t unresolvedErrors() const;
    std::size_t subscribe(Listener l);
    void unsubscribe(std::size_t token);

private:
    std::vector<Notice> notices_;
    std::uint64_t nextId_ = 1;
    std::size_t nextToken_ = 1;
    std::map<std::size_t, Listener> listeners_;
    void notify();
    void trim();
};

struct JobCounts {
    std::size_t queued = 0, running = 0, done = 0, failed = 0, cancelled = 0, timeout = 0;
    bool operator==(const JobCounts&) const = default;
};
// From the job manager's state strings (queued, running, done, failed, cancelled, timeout); others are ignored.
JobCounts countJobs(const std::vector<std::string>& states);
// "2 running, 1 queued, 1 failed" (zero parts omitted) or "No background jobs".
std::string jobSummaryText(const JobCounts& c);

// MG-313 save failure: key "save", Error, sticky, action Retry save.
Notice saveFailedNotice(std::optional<std::uint64_t> safeRevision, std::string message);
// One notice per finished job (key "job:<id>"): done -> Success; failed / timeout -> Error (sticky); cancelled -> Info.
Notice jobNotice(int id, std::string name, std::string state, std::string message);
// MG-3935: a composed song that was not put in place (the job's key, Warning): takes the place of "<name>: done".
Notice composedSongKeptNotice(int id, std::string name, std::string reason, std::string place = {});  // place: where it is kept, a sentence
// MG-4802: an answer of the paid Compose whose song is not in place. `saved`: as a file. `makesSong`: it is a valid plan.
inline constexpr const char* kPlanKeptKey = "compose:plan_kept";
enum class PlanPlace {
    OnDisk,
    EarlierInWindow,  // this one is on disk; an earlier one is only in the window
    NotSaved,         // only in the window: its file could not be written
    Refused,          // only in the window: a safety check refused it (MG-4612)
};
std::string planPlaceText(PlanPlace place);
Notice planKeptNotice(bool atStart, PlanPlace place, bool makesSong);
// A status-bar message as a coalesced Info notice (key "status:<text>").
Notice statusNotice(std::string text);

}  // namespace mg::shell
