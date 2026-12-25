// MG-3034: run timeline of a compose (include/midigenesis/orchestration/run_timeline.h).
#include "midigenesis/orchestration/run_timeline.h"

#include <algorithm>

#include "midigenesis/orchestration/fullsong_records.h"

namespace mg::orch {

namespace {

int stageRank(TaskKind k) {
    if (k == TaskKind::Harmony || k == TaskKind::Motif) return 0;
    if (k == TaskKind::Bass || k == TaskKind::Rhythm) return 1;
    return 2;
}
const char* stageName(int rank) { return rank == 0 ? "foundation" : rank == 1 ? "rhythm" : "orchestration"; }

bool rejectedKind(const std::string& kind) {
    return kind == "conflict" || kind == "rejected_answer" || kind == "truncated" || kind == "refused" || kind == "loop_limit";
}

Json entryJson(const TimelineEntry& e) {
    Json j = Json::object();
    j["position"] = e.position;
    j["stage"] = e.stage;
    j["section"] = e.section;
    j["track"] = e.track;
    j["from_bar"] = e.fromBar;
    j["to_bar"] = e.toBar;
    j["key"] = e.key;
    j["mark"] = e.mark;
    j["kind"] = e.kind;
    j["error_code"] = e.errorCode;
    return j;
}

}  // namespace

RunTimeline runTimeline(const std::vector<WindowReport>& windows) {
    std::vector<std::size_t> order(windows.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const StudyWindow &x = windows[a].window, &y = windows[b].window;
        const int sx = stageRank(x.kind), sy = stageRank(y.kind);
        if (sx != sy) return sx < sy;
        return (x.index % 2) < (y.index % 2);
    });
    RunTimeline t;
    std::size_t trailing = 0;  // not-accepted windows at the end of the run
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
        const WindowReport& w = windows[order[pos]];
        // An engine window that wrote nothing and asked nobody had nothing planned (the workflow's own rule for its
        // missing parts, full_song_workflow.cpp "nothing was planned here"): it is not a part of the run.
        if (w.outcome == JobOutcome::Analysis && !w.provider && w.attempts.empty() && w.patch.add.empty()) continue;
        if (windowAccepted(w)) {
            trailing = 0;
            continue;
        }
        TimelineEntry e;
        e.position = static_cast<int>(pos + 1);
        e.stage = stageName(stageRank(w.window.kind));
        e.section = w.window.section;
        e.track = w.window.track;
        e.fromBar = w.window.fromBar;
        e.toBar = w.window.toBar;
        e.key = w.window.key;
        e.kind = windowClass(w);
        e.mark = rejectedKind(e.kind) ? "rejected" : "stopped";
        e.errorCode = w.errorCode;
        (e.mark == "rejected" ? t.rejected : t.stopped) += 1;
        t.entries.push_back(std::move(e));
        ++trailing;
    }
    if (trailing >= 2) {
        Cascade c;
        c.entry = t.entries[t.entries.size() - trailing];
        c.chain = trailing;
        c.after = trailing - 1;
        t.cascade = std::move(c);
    }
    return t;
}

Json runTimelineJson(const RunTimeline& t) {
    Json j = Json::object();
    j["schema"] = "mg.run_timeline/1";
    j["rejected"] = static_cast<std::int64_t>(t.rejected);
    j["stopped"] = static_cast<std::int64_t>(t.stopped);
    Json entries = Json::array();
    for (const auto& e : t.entries) entries.push(entryJson(e));
    j["entries"] = entries;
    if (t.cascade) {
        Json c = entryJson(t.cascade->entry);
        c["chain"] = static_cast<std::int64_t>(t.cascade->chain);
        c["after"] = static_cast<std::int64_t>(t.cascade->after);
        j["cascade"] = c;
    } else {
        j["cascade"] = Json();
    }
    return j;
}

std::string runTimelineLine(const RunTimeline& t) {
    std::string s = "timeline: " + std::to_string(t.rejected) + " rejected, " + std::to_string(t.stopped) + " stopped; ";
    if (!t.cascade) return s + "no cascading failure";
    const TimelineEntry& e = t.cascade->entry;
    return s + "cascade from " + e.stage + " " + e.track + " bars " + std::to_string(e.fromBar) + "-" + std::to_string(e.toBar) + " (" + e.kind +
           ", " + (e.errorCode.empty() ? std::string("no code") : e.errorCode) + "), " + std::to_string(t.cascade->after) + " parts after it";
}

}  // namespace mg::orch
