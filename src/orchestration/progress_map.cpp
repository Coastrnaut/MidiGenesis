// MG-469 progress map: track x section statuses derived from stored tasks and approval moves (read-only).
#include "midigenesis/orchestration/progress_map.h"

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace mg::orch {

namespace {

constexpr ProgressStatus kPrecedence[] = {ProgressStatus::Blocked, ProgressStatus::Running, ProgressStatus::Draft, ProgressStatus::Queued,
                                          ProgressStatus::Approved};

bool overlaps(int aFrom, int aTo, int bFrom, int bTo) { return aFrom <= bTo && bFrom <= aTo; }

// The region of a task: its current assignment scope (the planned region when unassigned).
const TaskRegion& regionOf(const SessionTaskView& t) { return t.assignment.role.empty() ? t.region : t.assignment.scope.region; }

}  // namespace

std::string_view progressStatusWord(ProgressStatus s) {
    switch (s) {
        case ProgressStatus::NotStarted: return "not started";
        case ProgressStatus::Queued: return "queued";
        case ProgressStatus::Running: return "running";
        case ProgressStatus::Draft: return "draft";
        case ProgressStatus::Approved: return "approved";
        case ProgressStatus::Blocked: return "blocked";
    }
    return "not started";
}

TaskProgress taskProgress(const SessionTaskView& t, const SessionView& session) {
    switch (t.state) {
        case TaskState::Cancelled: return {std::nullopt, "cancelled"};
        case TaskState::Running: return {ProgressStatus::Running, t.dispatchIntent ? "running; a request may have been sent" : "running"};
        case TaskState::WaitingApproval: return {ProgressStatus::Draft, "waiting for the person's approval"};
        case TaskState::Failed: return {ProgressStatus::Blocked, "failed"};
        case TaskState::Interrupted: return {ProgressStatus::Blocked, "interrupted"};
        case TaskState::Uncertain: return {ProgressStatus::Blocked, "uncertain: a request may have been sent"};
        case TaskState::Succeeded: {
            // Approved only when the stored history holds the person's approve move.
            for (const auto& h : t.history)
                if (h.from == TaskState::WaitingApproval && h.to == TaskState::Succeeded && h.actor == "user")
                    return {ProgressStatus::Approved, "approved by the person"};
            return {ProgressStatus::Draft, "completed without an approval move"};
        }
        case TaskState::Queued:
        case TaskState::Ready: {
            // Blocked when any direct or indirect prerequisite failed, was cancelled, was interrupted or is uncertain
            // (the task cannot run until the person acts); otherwise queued, naming the direct prerequisites not done.
            std::vector<std::string> stack(t.prerequisites.rbegin(), t.prerequisites.rend());
            std::set<std::string, std::less<>> seen;
            while (!stack.empty()) {
                const std::string key = stack.back();
                stack.pop_back();
                if (!seen.insert(key).second) continue;
                const auto* p = session.task(key);
                if (!p) continue;
                if (p->state == TaskState::Failed || p->state == TaskState::Cancelled || p->state == TaskState::Interrupted ||
                    p->state == TaskState::Uncertain)
                    return {ProgressStatus::Blocked, "prerequisite " + key + " " + std::string(taskStateName(p->state))};
                for (auto it = p->prerequisites.rbegin(); it != p->prerequisites.rend(); ++it) stack.push_back(*it);
            }
            std::string waiting;
            for (const auto& key : t.prerequisites)
                if (const auto* p = session.task(key); p && p->state != TaskState::Succeeded) waiting += (waiting.empty() ? "" : ", ") + key;
            return {ProgressStatus::Queued, waiting.empty() ? std::string(taskStateName(t.state)) : "waiting for " + waiting};
        }
    }
    return {ProgressStatus::Blocked, "unknown state"};
}

std::string ProgressCell::text() const {
    if (status == ProgressStatus::NotStarted) return "not started";
    std::string s = std::string(progressStatusWord(status)) + " (";
    bool first = true;
    for (auto st : kPrecedence) {
        const auto n = counts[static_cast<std::size_t>(st)];
        if (n == 0) continue;
        s += (first ? "" : ", ") + std::to_string(n) + " " + std::string(progressStatusWord(st));
        first = false;
    }
    return s + ")";
}

std::size_t ProgressMap::cellsWithStatus(ProgressStatus s) const {
    return static_cast<std::size_t>(std::count_if(cells.begin(), cells.end(), [s](const ProgressCell& c) { return c.status == s; }));
}

std::string ProgressMap::cellLabel(std::size_t row, std::size_t column) const {
    const auto& r = rows[row];
    const auto& c = columns[column];
    std::string where = c.outside ? std::string("outside sections") : c.label + " (bars " + std::to_string(c.fromBar) + "-" + std::to_string(c.toBar) + ")";
    const auto& cl = cell(row, column);
    std::string s = r.name + ", " + where + ": " + std::string(vizCue(progressStatusWord(cl.status)).symbol) + " " + cl.text();
    for (const auto& t : cl.tasks) s += "; " + t.key + " " + std::string(progressStatusWord(t.status)) + " (" + t.reason + ")";
    return s;
}

std::string ProgressMap::text() const {
    std::string s = "Progress map - " + (session ? "session " + session->str() : std::string("no session")) + ": " + std::to_string(tasks) +
                    " task(s), " + std::to_string(cancelled) + " cancelled\n";
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (std::size_t c = 0; c < columns.size(); ++c) s += cellLabel(r, c) + "\n";
    return s;
}

ProgressMap buildProgressMap(const Composition& song, const SessionView* session) {
    ProgressMap m;
    for (const auto& t : song.tracks) m.rows.push_back({t.id, t.name, false});
    for (const auto& sec : song.sections) m.columns.push_back({sec.label, sec.startBar + 1, sec.startBar + sec.bars, false});
    // Rows for task track names the song lacks; the outside column when needed.
    bool needOutside = song.sections.empty();
    if (session) {
        m.session = session->record.id;
        for (const auto& t : session->tasks) {
            for (const auto& name : t.assignment.scope.tracks)
                if (std::none_of(m.rows.begin(), m.rows.end(), [&](const ProgressRow& r) { return r.name == name; }))
                    m.rows.push_back({0, name, true});
            const auto& reg = regionOf(t);
            if (!reg.song && std::none_of(m.columns.begin(), m.columns.end(),
                                          [&](const ProgressColumn& c) { return !c.outside && overlaps(reg.fromBar, reg.toBar, c.fromBar, c.toBar); }))
                needOutside = true;
        }
    }
    if (needOutside) m.columns.push_back({"outside sections", 0, 0, true});
    m.cells.assign(m.rows.size() * m.columns.size(), ProgressCell{});
    if (!session) return m;
    m.tasks = session->tasks.size();
    for (const auto& t : session->tasks) {
        const auto prog = taskProgress(t, *session);
        if (!prog.status) {
            ++m.cancelled;
            continue;
        }
        const auto& reg = regionOf(t);
        const auto& tracks = t.assignment.scope.tracks;
        for (std::size_t c = 0; c < m.columns.size(); ++c) {
            const auto& col = m.columns[c];
            bool covers = reg.song;
            if (!covers && !col.outside) covers = overlaps(reg.fromBar, reg.toBar, col.fromBar, col.toBar);
            if (!covers && col.outside)
                covers = std::none_of(m.columns.begin(), m.columns.end(),
                                      [&](const ProgressColumn& o) { return !o.outside && overlaps(reg.fromBar, reg.toBar, o.fromBar, o.toBar); });
            if (!covers) continue;
            for (std::size_t r = 0; r < m.rows.size(); ++r) {
                const auto& row = m.rows[r];
                const bool inScope = tracks.empty() ? !row.missing : std::find(tracks.begin(), tracks.end(), row.name) != tracks.end();
                if (!inScope) continue;
                auto& cell = m.cells[r * m.columns.size() + c];
                ++cell.counts[static_cast<std::size_t>(*prog.status)];
                const std::string role = t.assignment.role.empty() ? t.record.role : t.assignment.role;
                cell.tasks.push_back({t.key, role, t.record.id.str(), *prog.status, prog.reason});
            }
        }
    }
    for (auto& cell : m.cells) {
        if (cell.tasks.empty()) continue;
        for (auto st : kPrecedence)
            if (cell.counts[static_cast<std::size_t>(st)] > 0) {
                cell.status = st;
                break;
            }
    }
    return m;
}

Result<ProgressMap> progressMapFor(ws::WorkspaceService& service, const ws::SessionId& session, std::string_view branch) {
    auto snap = service.snapshot(branch);
    if (!snap.ok()) return snap.error();
    SessionView view;
    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto v = loadSessionFrom(*rd.value(), session);
        if (!v.ok()) return v.error();
        view = std::move(v).value();
    }
    return buildProgressMap(snap.value().envelope.score, &view);
}

}  // namespace mg::orch
