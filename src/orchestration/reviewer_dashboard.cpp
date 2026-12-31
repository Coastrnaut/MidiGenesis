// Reviewer dashboard (MG-480). Contract: specs/480-mg-480-reviewer-dashboard/contracts/reviewer-dashboard.md.
#include "midigenesis/orchestration/reviewer_dashboard.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <cstdio>
#include <map>
#include <set>

#include "midigenesis/orchestration/independent_critic.h"

namespace mg::orch {

namespace {

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.3g", v);
    return buf;
}

std::string barsText(int bar, int bars) { return bars <= 1 ? "bar " + std::to_string(bar) : "bars " + std::to_string(bar) + "-" + std::to_string(bar + bars - 1); }

int rank(CoverageStatus s) {
    switch (s) {
        case CoverageStatus::ReviewedCurrent: return 4;
        case CoverageStatus::ReviewedOlder: return 3;
        case CoverageStatus::Pending: return 2;
        case CoverageStatus::Failed: return 1;
        case CoverageStatus::None: return 0;
    }
    return 0;
}

bool sameCitation(const CritiqueCitation& c, const CriticFinding& f) {
    return c.located && c.metric == f.metric && c.kind == f.kind && c.track == f.track && c.bar == f.bar;
}

}  // namespace

std::string_view coverageStatusName(CoverageStatus s) {
    switch (s) {
        case CoverageStatus::ReviewedCurrent: return "reviewed_current";
        case CoverageStatus::ReviewedOlder: return "reviewed_older";
        case CoverageStatus::Pending: return "pending";
        case CoverageStatus::Failed: return "failed";
        case CoverageStatus::None: return "none";
    }
    return "none";
}

std::string_view coverageStatusWords(CoverageStatus s) {
    switch (s) {
        case CoverageStatus::ReviewedCurrent: return "reviewed at this version";
        case CoverageStatus::ReviewedOlder: return "reviewed at an older version (the song changed since)";
        case CoverageStatus::Pending: return "review pending";
        case CoverageStatus::Failed: return "review failed, cancelled or interrupted";
        case CoverageStatus::None: return "not reviewed";
    }
    return "not reviewed";
}

std::string DashboardFinding::text() const {
    std::string s = metric + " (" + kind + ") at " + barsText(bar, bars) + (track.empty() ? "" : ", track " + track) + ": measured " + num(value) +
                    ", typical " + num(typical) + ", deviation " + num(deviation);
    if (!sections.empty()) {
        s += "; section";
        for (std::size_t i = 0; i < sections.size(); ++i) s += (i ? ", " : " ") + sections[i];
    }
    if (!targetedBy.empty()) s += "; still measured after critique round " + targetedBy.front();
    return s;
}

std::string ResolvedFinding::text() const {
    return citation.metric + " (" + citation.kind + ") at " + barsText(citation.bar, citation.bars) + (citation.track.empty() ? "" : ", track " + citation.track) +
           ": cited by kept critique round " + round + "; no longer flagged at this version";
}

std::string NotResolvedFinding::text() const {
    if (!citation.located)  // MG-2672: no bar, and nothing is said about whether it is still flagged
        return citation.metric + (citation.kind.empty() ? "" : " (" + citation.kind + ")") + (citation.track.empty() ? "" : ", track " + citation.track) +
               ", not located in the song: cited by kept critique round " + round + "; not counted as resolved: " + reason;
    return citation.metric + " (" + citation.kind + ") at " + barsText(citation.bar, citation.bars) + (citation.track.empty() ? "" : ", track " + citation.track) +
           ": cited by kept critique round " + round + "; no longer flagged at this version, not counted as resolved: " + reason;
}

RoundResolution roundResolution(const Composition* before, const Composition* after, const CritiqueCitation& c, double deviationBefore,
                                double deviationAfter) {
    RoundResolution r;
    if (!before || !after) {
        r.reason = kNoRoundVersion;
        return r;
    }
    const int first = std::max(1, c.bar), last = first + std::max(1, c.bars) - 1;
    const bool trackSlice = c.kind == "track";
    struct Held {
        const Note* note;
        const std::string* track;
    };
    auto index = [](const Composition& comp) {
        std::map<StableId, Held> m;
        for (const auto& t : comp.tracks)
            for (const auto& n : t.notes) m.emplace(n.id, Held{&n, &t.name});
        return m;
    };
    const auto a = index(*before), b = index(*after);
    auto inBars = [&](const Composition& comp, const Held& h) {
        if (trackSlice && *h.track != c.track) return false;
        const int bar = comp.timeMap.tickToBar(h.note->start).bar + 1;
        return bar >= first && bar <= last;
    };
    for (const auto& [id, h] : a) {
        auto it = b.find(id);
        if (it == b.end()) {
            if (inBars(*before, h)) ++r.notesInBars;
        } else if (!(*h.note == *it->second.note) || *h.track != *it->second.track) {
            if (inBars(*before, h) || inBars(*after, it->second)) ++r.notesInBars;
        }
    }
    for (const auto& [id, h] : b)
        if (!a.count(id) && inBars(*after, h)) ++r.notesInBars;
    if (r.notesInBars == 0) {
        r.reason = "the round changed no note in " + barsText(first, last - first + 1) + (trackSlice && !c.track.empty() ? " of track " + c.track : "");
        return r;
    }
    if (!(std::abs(deviationAfter) < std::abs(deviationBefore))) {
        r.reason = "the deviation did not move toward the typical value (" + num(deviationBefore) + " to " + num(deviationAfter) + ")";
        return r;
    }
    r.resolved = true;
    return r;
}

std::string CoverageRow::text() const {
    std::string s = section + " (" + barsText(fromBar, toBar - fromBar + 1) + "): " + std::string(coverageStatusWords(status));
    if (!tasks.empty()) s += " - " + std::to_string(tasks.size()) + " task(s)";
    return s;
}

std::size_t ReviewerDashboard::sectionsWith(CoverageStatus s) const {
    return static_cast<std::size_t>(std::count_if(coverage.begin(), coverage.end(), [&](const CoverageRow& r) { return r.status == s; }));
}

std::vector<std::string> ReviewerDashboard::findingIdsInSection(std::string_view section) const {
    std::vector<std::string> out;
    for (const auto& f : findings)
        if (std::find(f.sections.begin(), f.sections.end(), section) != f.sections.end()) out.push_back(f.id);
    return out;
}

std::string ReviewerDashboard::countsText() const {
    return std::to_string(unresolvedCount()) + " unresolved measured finding(s); " + std::to_string(resolvedCount()) +
           " earlier finding(s) no longer flagged and resolved; " + std::to_string(notResolvedCount()) +
           " no longer flagged but not counted as resolved; " + std::to_string(notMeasuredCount()) + " metric(s) not measured; " +
           std::to_string(sectionsWith(CoverageStatus::ReviewedCurrent)) + " of " + std::to_string(coverage.size()) +
           " section(s) reviewed at this version";
}

std::string ReviewerDashboard::text() const {
    std::string s = basis + "\n";
    if (!criticError.empty()) s += "Measurements could not be made on this version (" + criticError + "); nothing was measured.\n";
    s += countsText() + "\nCoverage:\n";
    for (const auto& r : coverage) s += "- " + r.text() + "\n";
    s += "Unresolved measured findings:\n";
    for (const auto& f : findings) s += "- " + f.text() + "\n";
    if (!resolved.empty()) {
        s += "No longer flagged:\n";
        for (const auto& r : resolved) s += "- " + r.text() + "\n";
    }
    if (!notResolved.empty()) {
        s += "No longer flagged, not counted as resolved:\n";
        for (const auto& r : notResolved) s += "- " + r.text() + "\n";
    }
    if (!notMeasured.empty()) {
        s += "Not measured:\n";
        for (const auto& n : notMeasured) s += "- " + n.metric + ": " + n.reason + "\n";
    }
    for (const auto& n : notes) s += "Note: " + n + "\n";
    return s;
}

Result<ReviewerDashboard> buildReviewerDashboard(ws::WorkspaceService& song, SessionService& sessions, std::string_view branch) {
    auto snap = song.snapshot(branch);
    if (!snap.ok()) return snap.error();
    const ws::Snapshot& head = snap.value();
    ReviewerDashboard d;
    d.branch = std::string(branch);
    d.revision = head.revision.id;
    d.basis = kMeasurementBasis;
    const Composition& score = head.envelope.score;

    // Sections (1-based bars); a song without sections is one "whole song" row.
    struct Sec {
        std::string label;
        int from, to;
    };
    std::vector<Sec> secs;
    for (const auto& s : score.sections)
        if (s.bars > 0) secs.push_back({s.label, s.startBar + 1, s.startBar + s.bars});
    if (secs.empty()) secs.push_back({"whole song", 1, std::max(1, score.totalBars())});

    // Measured findings.
    CriticInput input;
    input.score = score;  // no intent constraints: the same input the citation check uses
    const CriticReport report = critique(input);
    d.criticError = report.error;
    d.metricsEvaluated = report.metrics;
    for (const auto& u : report.unknowns) d.notMeasured.push_back({u.metric, u.reason});
    for (const auto& f : report.findings) {
        DashboardFinding df;
        df.id = f.id;
        df.metric = f.metric;
        df.kind = f.kind;
        df.track = f.track;
        df.bar = f.bar;
        df.bars = f.bars;
        df.value = f.value;
        df.typical = f.typical;
        df.deviation = f.deviation;
        for (const auto& s : secs)
            if (f.bar <= s.to && f.bar + f.bars - 1 >= s.from) df.sections.push_back(s.label);
        d.findings.push_back(std::move(df));
    }

    // Review tasks of sessions on this branch, and their kept critique rounds.
    for (auto& s : secs) d.coverage.push_back(CoverageRow{s.label, s.from, s.to, CoverageStatus::None, {}});
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    std::set<std::string> decided;                       // citation keys resolved by a kept round
    std::map<std::string, NotResolvedFinding> pending;   // citation keys no round resolved (yet), first round's reason
    std::vector<std::string> pendingOrder;
    std::map<std::string, std::string> lastKept;          // "<task>/<loop>" -> the last kept round's version
    for (const auto& rec : list.value()) {
        if (rec.branch != head.branch.id) continue;
        auto v = sessions.load(rec.id);
        if (!v.ok()) {
            d.notes.push_back("Session " + rec.id.str() + " could not be read: " + v.error().message);
            continue;
        }
        for (const auto& t : v.value().tasks) {
            // Critique rounds of any task of the session (subject = task id).
            auto rd = song.store().read();
            if (rd.ok()) {
                auto evs = rd.value()->eventsFor(t.record.id.str());
                if (evs.ok())
                    for (const auto& e : evs.value()) {
                        if (e.kind != kCritiqueRoundEvent) continue;
                        auto j = Json::parse(e.payload);
                        auto r = j.ok() ? critiqueRoundFromJson(j.value()) : Result<CritiqueRoundRecord>::fail("orch.critique.record", "unreadable");
                        if (!r.ok()) {
                            d.notes.push_back("A critique record of task " + t.key + " could not be read and was ignored");
                            continue;
                        }
                        const auto& round = r.value();
                        if (!round.kept) continue;
                        const std::string ref = t.record.id.str() + "/" + round.loop + "#" + std::to_string(round.round);
                        bool measured = false;
                        for (std::size_t i = 0; i < report.findings.size(); ++i)
                            if (sameCitation(round.citation, report.findings[i])) {
                                measured = true;
                                d.findings[i].targetedBy.push_back(ref);
                            }
                        // MG-3333: the version the round started from is the previous kept round's of this task and loop,
                        // else the first parent of the round's own version.
                        const std::string loopKey = t.record.id.str() + "/" + round.loop;
                        std::optional<std::string> beforeRev;
                        if (auto p = lastKept.find(loopKey); p != lastKept.end()) beforeRev = p->second;
                        if (round.candidateRevision) lastKept[loopKey] = *round.candidateRevision;
                        else lastKept.erase(loopKey);
                        const std::string key = round.citation.metric + "|" + round.citation.kind + "|" + round.citation.track + "|" +
                                                (round.citation.located ? std::to_string(round.citation.bar) : std::string("not located"));
                        if (measured || decided.count(key)) continue;
                        RoundResolution res;
                        if (!round.citation.located) {  // MG-2672: the citation check refuses it, and its words are the reason
                            res.reason = verifyFindingCitation(score, round.citation).error().message;
                        } else if (!round.candidateRevision) {
                            res.reason = kNoRoundVersion;
                        } else {
                            auto after = song.snapshotAt(*round.candidateRevision);
                            if (after.ok() && !beforeRev && !after.value().revision.parents.empty())
                                beforeRev = after.value().revision.parents.front().str();
                            auto before = after.ok() && beforeRev ? song.snapshotAt(*beforeRev) : Result<ws::Snapshot>::fail("orch.critique.record", "no parent");
                            if (!after.ok() || !before.ok()) res.reason = kRoundVersionUnreadable;
                            else res = roundResolution(&before.value().envelope.score, &after.value().envelope.score, round.citation, round.deviationBefore,
                                                       round.deviationAfter);
                        }
                        if (res.resolved) {
                            decided.insert(key);
                            d.resolved.push_back(ResolvedFinding{round.citation, ref});
                            pending.erase(key);
                        } else if (!pending.count(key)) {
                            pending.emplace(key, NotResolvedFinding{round.citation, ref, res.reason});
                            pendingOrder.push_back(key);
                        }
                    }
            }
            if (t.kind != TaskKind::Review) continue;
            CoverageStatus st = CoverageStatus::None;
            switch (t.state) {
                case TaskState::Succeeded:
                    st = t.record.baseRevision == head.revision.id ? CoverageStatus::ReviewedCurrent : CoverageStatus::ReviewedOlder;
                    break;
                case TaskState::Queued:
                case TaskState::Ready:
                case TaskState::Running:
                case TaskState::WaitingApproval: st = CoverageStatus::Pending; break;
                default: st = CoverageStatus::Failed; break;
            }
            for (auto& row : d.coverage) {
                const bool overlaps = t.region.song || (t.region.fromBar <= row.toBar && t.region.toBar >= row.fromBar);
                if (!overlaps) continue;
                row.tasks.push_back(t.record.id.str());
                if (rank(st) > rank(row.status)) row.status = st;
            }
        }
    }
    for (const auto& k : pendingOrder)
        if (auto it = pending.find(k); it != pending.end()) d.notResolved.push_back(it->second);
    return d;
}

Status verifyDashboardFindings(const ReviewerDashboard& d, const Composition& score) {
    for (const auto& f : d.findings) {
        const CritiqueCitation c{"critic", f.metric, f.kind, f.track, f.bar, f.bars, f.value, f.typical, f.deviation};
        if (auto s = verifyFindingCitation(score, c); !s.ok()) return s;
    }
    return okStatus();
}

}  // namespace mg::orch
