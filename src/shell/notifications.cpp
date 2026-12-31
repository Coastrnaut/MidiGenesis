// Studio 2.0 progress and notifications (MG-400). See include/midigenesis/shell/notifications.h.
#include "midigenesis/shell/notifications.h"

#include <algorithm>

namespace mg::shell {

std::string_view severityId(Severity s) {
    switch (s) {
        case Severity::Info: return "info";
        case Severity::Success: return "success";
        case Severity::Warning: return "warning";
        case Severity::Error: return "error";
    }
    return "info";
}

std::string_view noticeSourceId(NoticeSource s) {
    switch (s) {
        case NoticeSource::Status: return "status";
        case NoticeSource::Job: return "job";
        case NoticeSource::Save: return "save";
        case NoticeSource::Export: return "export";
        case NoticeSource::Provider: return "provider";
    }
    return "status";
}

std::uint64_t NotificationCenter::post(Notice n) {
    if (n.severity == Severity::Error) n.sticky = true;
    n.resolved = false;
    if (!n.key.empty()) {
        auto it = std::find_if(notices_.begin(), notices_.end(), [&](const Notice& x) { return x.key == n.key; });
        if (it != notices_.end()) {
            Notice merged = std::move(n);
            merged.id = it->id;
            merged.count = it->count + 1;
            notices_.erase(it);
            notices_.insert(notices_.begin(), std::move(merged));
            const std::uint64_t id = notices_.front().id;
            notify();
            return id;
        }
    }
    n.id = nextId_++;
    n.count = 1;
    notices_.insert(notices_.begin(), std::move(n));
    trim();
    const std::uint64_t id = notices_.front().id;
    notify();
    return id;
}

std::uint64_t NotificationCenter::replace(Notice n) {
    const std::string key = n.key;
    const Notice* old = key.empty() ? nullptr : find(key);
    if (!old) return post(std::move(n));
    for (Notice& x : notices_)
        if (x.key == key) --x.count;  // post() counts it again
    return post(std::move(n));
}

void NotificationCenter::trim() {
    // Drop the oldest notice that is resolved or not sticky; unresolved sticky errors are never dropped.
    while (notices_.size() > kMaxNotices) {
        auto victim = std::find_if(notices_.rbegin(), notices_.rend(), [](const Notice& x) { return x.resolved || !x.sticky; });
        if (victim == notices_.rend()) break;
        notices_.erase(std::next(victim).base());
    }
}

bool NotificationCenter::resolve(std::string_view key) {
    for (Notice& n : notices_)
        if (n.key == key && !n.resolved) {
            n.resolved = true;
            notify();
            return true;
        }
    return false;
}

bool NotificationCenter::dismiss(std::uint64_t id) {
    for (Notice& n : notices_)
        if (n.id == id && !n.resolved) {
            n.resolved = true;
            notify();
            return true;
        }
    return false;
}

std::optional<Notice> NotificationCenter::banner() const {
    const Notice* best = nullptr;
    for (const Notice& n : notices_) {  // newest first: the first of the highest severity wins
        if (n.resolved || n.severity < Severity::Warning) continue;
        if (!best || n.severity > best->severity) best = &n;
    }
    if (!best) return std::nullopt;
    return *best;
}

const Notice* NotificationCenter::find(std::string_view key) const {
    for (const Notice& n : notices_)
        if (n.key == key) return &n;
    return nullptr;
}

std::size_t NotificationCenter::unresolvedErrors() const {
    return static_cast<std::size_t>(std::count_if(notices_.begin(), notices_.end(), [](const Notice& n) {
        return !n.resolved && n.severity == Severity::Error;
    }));
}

std::size_t NotificationCenter::subscribe(Listener l) {
    const std::size_t t = nextToken_++;
    listeners_[t] = std::move(l);
    return t;
}

void NotificationCenter::unsubscribe(std::size_t token) { listeners_.erase(token); }

void NotificationCenter::notify() {
    const auto copy = listeners_;  // a listener may unsubscribe
    for (const auto& [t, l] : copy) l();
}

JobCounts countJobs(const std::vector<std::string>& states) {
    JobCounts c;
    for (const std::string& s : states) {
        if (s == "queued") ++c.queued;
        else if (s == "running") ++c.running;
        else if (s == "done") ++c.done;
        else if (s == "failed") ++c.failed;
        else if (s == "cancelled") ++c.cancelled;
        else if (s == "timeout") ++c.timeout;
    }
    return c;
}

std::string jobSummaryText(const JobCounts& c) {
    std::string out;
    auto part = [&](std::size_t n, const char* what) {
        if (n == 0) return;
        if (!out.empty()) out += ", ";
        out += std::to_string(n) + " " + what;
    };
    part(c.running, "running");
    part(c.queued, "queued");
    part(c.failed + c.timeout, "failed");
    return out.empty() ? std::string("No background jobs") : out;
}

Notice saveFailedNotice(std::optional<std::uint64_t> safeRevision, std::string message) {
    Notice n;
    n.key = "save";
    n.source = NoticeSource::Save;
    n.severity = Severity::Error;
    n.sticky = true;
    n.title = "Save failed";
    n.happened = message.empty() ? std::string("Your latest change could not be written.") : "Your latest change could not be written: " + message;
    n.safe = safeRevision ? "Revision " + std::to_string(*safeRevision) + " and everything before it are safe."
                          : std::string("Nothing has been saved yet.");
    n.notSaved = "Your latest change. Paid requests are paused until saving works.";
    n.details = message;
    n.actions = {{"retrySave", "Retry save"}};
    return n;
}

Notice jobNotice(int id, std::string name, std::string state, std::string message) {
    Notice n;
    n.key = "job:" + std::to_string(id);
    n.source = NoticeSource::Job;
    n.details = message;
    if (state == "done") {
        n.severity = Severity::Success;
        n.title = name + ": done";
    } else if (state == "failed" || state == "timeout") {
        n.severity = Severity::Error;
        n.title = name + (state == "failed" ? ": failed" : ": timed out");
        n.happened = message.empty() ? std::string("The job did not finish.") : message;
        n.safe = "The song was not changed by this job.";
        n.notSaved = "Nothing from this job was applied.";
        n.actions = {{"openJobs", "Open Jobs"}};
    } else {
        n.severity = Severity::Info;
        n.title = name + ": " + state;
    }
    return n;
}

std::string planPlaceText(PlanPlace place) {
    switch (place) {
    case PlanPlace::OnDisk: break;
    case PlanPlace::EarlierInWindow: return "It is saved on this computer. An earlier answer is not: it is kept only until you close the studio.";
    case PlanPlace::NotSaved: return "The answer could not be saved as a file. It is kept only until you close the studio.";
    case PlanPlace::Refused: return "This answer isn't stored as a file, because a safety check refused it. It is kept only until you close the studio.";
    }
    return "It is saved on this computer.";
}

Notice planKeptNotice(bool atStart, PlanPlace place, bool makesSong) {
    Notice n;
    n.key = kPlanKeptKey;
    n.source = NoticeSource::Job;
    n.severity = Severity::Warning;
    n.title = makesSong ? "A paid AI plan is kept" : "A paid AI answer is kept";
    n.happened = atStart ? "No song was made from it yet." : "The AI's answer had arrived, but its song is not in place.";
    n.safe = planPlaceText(place);
    n.safe += makesSong ? " You can make the song from it without asking the AI again." : " You can read it, but no song can be made from it.";
    n.actions = {{"showKeptPlans", makesSong ? "Show the plan" : "Show the answer"}};
    return n;
}

Notice composedSongKeptNotice(int id, std::string name, std::string reason, std::string place) {
    Notice n;
    n.key = "job:" + std::to_string(id);
    n.source = NoticeSource::Job;
    n.severity = Severity::Warning;
    n.title = name + ": the composed song is not in place";
    n.happened = std::move(reason);
    n.safe = place.empty() ? "The composed song is kept until you compose again or close the studio." : std::move(place);
    n.actions = {{"useComposedSong", "Use the composed song"}};
    return n;
}

Notice statusNotice(std::string text) {
    Notice n;
    n.key = "status:" + text;
    n.source = NoticeSource::Status;
    n.severity = Severity::Info;
    n.title = std::move(text);
    return n;
}

}  // namespace mg::shell
