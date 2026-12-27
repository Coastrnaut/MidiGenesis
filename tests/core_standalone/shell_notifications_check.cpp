// Qt-free notification center check (MG-400): links only mg_core; runs in every preset.
// Acceptance: no modal spam for routine work; error details accessible (the studio half is test_notifications).
// - coalescing by key, sticky errors, resolve / dismiss, banner choice (most severe unresolved >= warning, newest wins);
// - bound of 200: routine and resolved notices dropped oldest first, unresolved sticky errors never dropped;
// - job counting against an oracle over 500 random state sequences; summary text;
// - MG-313 fields of the save-failed notice; job notice severities; listener calls.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/notifications.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
struct Lcg {
    std::uint64_t s;
    std::uint32_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(s >> 33);
    }
    std::uint32_t below(std::uint32_t n) { return next() % n; }
};

int coalescingAndBanner() {
    NotificationCenter c;
    int calls = 0;
    const auto token = c.subscribe([&] { ++calls; });
    CHECK(!c.banner());
    const auto a = c.post(statusNotice("Compose done"));
    const auto b = c.post(statusNotice("Compose done"));
    CHECK(a == b && c.notices().size() == 1 && c.notices().front().count == 2);
    CHECK(!c.banner());  // routine notices never become a banner
    CHECK(!c.notices().front().sticky);
    const auto e = c.post(saveFailedNotice(41, "the disk is full"));
    CHECK(c.notices().front().sticky);
    auto ban = c.banner();
    CHECK(ban && ban->id == e && ban->title == "Save failed");
    Notice w;
    w.key = "warn";
    w.severity = Severity::Warning;
    w.title = "Budget near";
    (void)c.post(w);
    ban = c.banner();
    CHECK(ban && ban->key == "save");  // error outranks the newer warning
    CHECK(c.unresolvedErrors() == 1);
    CHECK(c.resolve("save"));
    CHECK(!c.resolve("save"));
    ban = c.banner();
    CHECK(ban && ban->key == "warn");
    CHECK(c.dismiss(ban->id));
    CHECK(!c.banner());
    CHECK(c.find("save") && c.find("save")->resolved);  // kept in history
    // re-posting a resolved key makes it unresolved again and counts it
    (void)c.post(saveFailedNotice(42, "again"));
    CHECK(c.find("save")->count == 2 && !c.find("save")->resolved);
    CHECK(c.banner()->key == "save");
    // newest error wins among errors
    (void)c.post(jobNotice(7, "Compose", "failed", "boom"));
    CHECK(c.banner()->key == "job:7");
    CHECK(calls >= 8);
    c.unsubscribe(token);
    const int before = calls;
    (void)c.post(statusNotice("x"));
    CHECK(calls == before);
    return 0;
}

int bound() {
    NotificationCenter c;
    (void)c.post(saveFailedNotice(1, "sticky"));
    for (int i = 0; i < 450; ++i) (void)c.post(statusNotice("routine " + std::to_string(i)));
    CHECK(c.notices().size() == kMaxNotices);
    CHECK(c.find("save") && !c.find("save")->resolved);  // the unresolved sticky error survived
    CHECK(c.find("status:routine 449") && !c.find("status:routine 0"));
    static_assert(kMaxNotices == 200);
    return 0;
}

int jobs() {
    Lcg rng{400};
    const char* states[] = {"queued", "running", "done", "failed", "cancelled", "timeout", "unknown"};
    for (int it = 0; it < 500; ++it) {
        std::vector<std::string> s;
        JobCounts want;
        const int n = static_cast<int>(rng.below(20));
        for (int i = 0; i < n; ++i) {
            const int k = static_cast<int>(rng.below(7));
            s.emplace_back(states[k]);
            switch (k) {
                case 0: ++want.queued; break;
                case 1: ++want.running; break;
                case 2: ++want.done; break;
                case 3: ++want.failed; break;
                case 4: ++want.cancelled; break;
                case 5: ++want.timeout; break;
                default: break;
            }
        }
        CHECK(countJobs(s) == want);
    }
    CHECK(jobSummaryText({}) == "No background jobs");
    JobCounts c;
    c.running = 2;
    c.queued = 1;
    c.failed = 1;
    c.done = 5;
    CHECK(jobSummaryText(c) == "2 running, 1 queued, 1 failed");
    c = {};
    c.done = 3;
    c.cancelled = 1;
    CHECK(jobSummaryText(c) == "No background jobs");
    // no percentage or estimate wording
    CHECK(jobSummaryText(JobCounts{3, 2, 0, 0, 0, 1}).find('%') == std::string::npos);
    return 0;
}

int texts() {
    const Notice s = saveFailedNotice(41, "the disk is full");
    CHECK(s.key == "save" && s.severity == Severity::Error && s.sticky);
    CHECK(s.happened.find("the disk is full") != std::string::npos);
    CHECK(s.safe == "Revision 41 and everything before it are safe.");
    CHECK(s.notSaved.find("Paid requests are paused") != std::string::npos);
    CHECK(s.actions.size() == 1 && s.actions[0].id == "retrySave" && s.actions[0].label == "Retry save");
    CHECK(saveFailedNotice(std::nullopt, "").safe == "Nothing has been saved yet.");
    CHECK(jobNotice(3, "Compose", "done", "").severity == Severity::Success);
    CHECK(jobNotice(3, "Compose", "done", "").title == "Compose: done");
    const Notice f = jobNotice(4, "Plan with Claude and compose", "failed", "consent_required");
    CHECK(f.severity == Severity::Error && f.key == "job:4" && f.details == "consent_required");
    CHECK(!f.safe.empty() && !f.notSaved.empty());
    CHECK(jobNotice(5, "Compose", "timeout", "").title == "Compose: timed out");
    CHECK(jobNotice(6, "Compose", "cancelled", "").severity == Severity::Info);
    // MG-3935: the corrected text takes the place of "done" and is not counted as a repetition.
    NotificationCenter center;
    const auto id = center.post(jobNotice(9, "Compose", "done", ""));
    CHECK(center.replace(composedSongKeptNotice(9, "Compose", "track 'Bass' is locked.")) == id);
    const Notice* kept = center.find("job:9");
    CHECK(kept && kept->count == 1 && kept->severity == Severity::Warning && kept->title.find("done") == std::string::npos);
    CHECK(kept->happened == "track 'Bass' is locked." && kept->actions.size() == 1 && kept->actions[0].id == "useComposedSong");
    CHECK(center.notices().size() == 1);
    center.replace(composedSongKeptNotice(10, "Compose", "x"));  // nothing to replace: posted
    CHECK(center.notices().size() == 2 && center.find("job:10")->count == 1);
    CHECK(severityId(Severity::Warning) == "warning" && noticeSourceId(NoticeSource::Export) == "export");
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_notifications_check) {
    if (coalescingAndBanner() || bound() || jobs() || texts()) return 1;
    std::printf("shell_notifications_check: OK\n");
    return 0;
}
