// Agent result summaries (MG-475). See include/midigenesis/orchestration/result_summaries.h.
#include "midigenesis/orchestration/result_summaries.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

namespace {

std::string shortHash(const std::string& h) { return h.substr(0, std::min<std::size_t>(12, h.size())); }

std::string providerLabel(const CandidateProvenance& p) {
    if (p.mock) return "scripted test result (mock), not a real model";
    if (p.providerProfile == "offline") return "native algorithms (offline)";
    return "provider profile " + p.providerProfile + (p.model.empty() ? std::string() : ", model label " + p.model);
}

std::string staleText(const StaleLabel& l) {
    std::string t;
    for (std::size_t i = 0; i < l.reasons.size(); ++i) t += (i ? ", " : "") + l.reasons[i].kind + " " + l.reasons[i].detail;
    return t + " (song changed in version " + l.causingRevision.str() + ")";
}

std::string conflictText(const ConflictRecord& c) {
    std::string t;
    for (std::size_t i = 0; i < c.reasons.size(); ++i) t += (i ? ", " : "") + c.reasons[i].kind + " " + c.reasons[i].detail;
    return t + " (could not be carried onto version " + c.checkedRevision.str() + ")";
}

OutputOutcome outcomeOf(DecisionChoice c) {
    return c == DecisionChoice::Approve ? OutputOutcome::Accepted : c == DecisionChoice::Reject ? OutputOutcome::Rejected : OutputOutcome::RevisionRequested;
}

EarlierDecision earlierOf(const ModeDecision& d) {
    return {outcomeOf(d.choice), d.rationale.empty() ? std::string(kNoReasonRecorded) : d.rationale, d.at};
}

bool isDigit(char c) { return c >= '0' && c <= '9'; }
char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

// Reads a positive whole number at text[i] (at most 6 digits); returns 0 when there is none.
int readNumber(std::string_view text, std::size_t& i) {
    std::size_t j = i;
    int n = 0;
    while (j < text.size() && isDigit(text[j]) && j - i < 6) n = n * 10 + (text[j++] - '0');
    if (j == i || (j < text.size() && isDigit(text[j]))) return 0;
    i = j;
    return n;
}

struct Rebased {
    std::string successor;
    std::string checked;
};

}  // namespace

std::string_view outputOutcomeName(OutputOutcome o) {
    switch (o) {
        case OutputOutcome::Accepted: return "accepted";
        case OutputOutcome::Rejected: return "rejected";
        case OutputOutcome::RevisionRequested: return "revision requested";
        case OutputOutcome::Withdrawn: return "withdrawn";
        case OutputOutcome::Waiting: return "waiting";
    }
    return "waiting";
}

std::string_view withdrawnCauseName(WithdrawnCause c) {
    switch (c) {
        case WithdrawnCause::None: return "none";
        case WithdrawnCause::Superseded: return "superseded";
        case WithdrawnCause::Conflict: return "conflict";
        case WithdrawnCause::Stale: return "stale";
        case WithdrawnCause::TaskCancelled: return "task cancelled";
    }
    return "none";
}

std::vector<int> barMarkers(std::string_view text) {
    std::set<int> bars;
    for (std::size_t i = 0; i + 3 < text.size(); ++i) {
        if (i > 0 && (std::isalnum(static_cast<unsigned char>(text[i - 1])) != 0)) continue;  // word start only
        if (lower(text[i]) != 'b' || lower(text[i + 1]) != 'a' || lower(text[i + 2]) != 'r') continue;
        std::size_t j = i + 3;
        if (j < text.size() && lower(text[j]) == 's') ++j;
        if (j >= text.size() || text[j] != ' ') continue;
        ++j;
        const int from = readNumber(text, j);
        if (from < 1) continue;
        int to = from;
        if (j + 1 < text.size() && text[j] == '-' && isDigit(text[j + 1])) {
            ++j;
            to = readNumber(text, j);
            if (to < from || to - from >= 64) continue;
        }
        if (j < text.size() && std::isalpha(static_cast<unsigned char>(text[j])) != 0) continue;  // "bar 9b" names nothing
        for (int b = from; b <= to; ++b) bars.insert(b);
    }
    return {bars.begin(), bars.end()};
}

std::string OutputLine::text() const {
    std::string t = std::string(outputOutcomeName(outcome));
    if (cause != WithdrawnCause::None) t += " (" + std::string(withdrawnCauseName(cause)) + ")";
    t += ": candidate " + shortHash(record) + " of " + taskKey + " by " + role + " [" + provider + "]";
    if (resultRevision) t += " as version " + resultRevision->str();
    t += " - reason: " + reason;
    for (const auto& a : also) t += "; " + a;
    t += ". Stored artifact: version " + candidateRevision.str() + " on " + candidateBranch + ", patch " + shortHash(patchHash) + ".";
    if (note) {
        t += " Person's note: \"" + *note + "\"";
        if (!bars.empty()) {
            t += " (bars ";
            for (std::size_t i = 0; i < bars.size(); ++i) t += (i ? ", " : "") + std::to_string(bars[i]);
            t += ")";
        }
        t += ".";
    }
    for (const auto& e : earlier)
        t += " Earlier decision: " + std::string(outputOutcomeName(e.choice)) + " at " + ws::formatUtc(e.at) + " - reason: " + e.rationale + ".";
    if (supersedes) {
        t += " Supersedes candidate " + shortHash(*supersedes);
        if (supersededDecision)
            t += " (" + std::string(outputOutcomeName(supersededDecision->choice)) + " - reason: " + supersededDecision->rationale + ")";
        t += ".";
    }
    return t;
}

std::string ResultOutcomeLine::text() const {
    std::string t = taskKey + " by " + role + ": " + (outcome == "quarantined" ? "result refused at validation (quarantined)" : outcome == "summarized" ? "result with no musical change (summarized)" : outcome);
    if (!issueCodes.empty()) {
        t += ", issues";
        for (const auto& c : issueCodes) t += " " + c;
    }
    return t + ".";
}

std::string ResultSummary::text() const {
    std::string t = "Results of session " + session.str() + " on branch " + branch + ": " + std::to_string(accepted) + " accepted, " +
                    std::to_string(rejected) + " rejected, " + std::to_string(revisionRequested) + " revision requested, " +
                    std::to_string(withdrawn) + " withdrawn, " + std::to_string(waiting) + " waiting; " + std::to_string(summarized) +
                    " result(s) with no musical change, " + std::to_string(quarantined) + " refused at validation.\n";
    if (lines.empty() && results.empty()) t += "No outputs were recorded for this session.\n";
    std::string role;
    for (const auto& l : lines) {
        if (l.role != role) {
            role = l.role;
            t += "Role " + role + ":\n";
        }
        t += "- " + l.text() + "\n";
        if (l.summary) t += "  " + std::string(kRationaleHeading) + ": " + *l.summary + " (" + kRationaleDisclaimer + ")\n";
    }
    for (const auto& r : results) t += "- " + r.text() + "\n";
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<ResultSummary> buildResultSummary(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session) {
    auto sv = sessions.load(session);
    if (!sv.ok()) return sv.error();
    const auto& v = sv.value();
    auto head = song.snapshot(v.record.branch.str());
    if (!head.ok()) return head.error();
    ResultSummary out;
    out.session = session;
    out.branch = head.value().branch.name;
    std::map<std::string, ModeDecision> decisionOf;
    std::map<std::string, std::vector<ModeDecision>> historyOf;  // MG-2527: every patch decision per candidate, oldest first
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        auto ds = sessionDecisions(*rd.value(), session);
        if (!ds.ok()) return ds.error();
        for (const auto& d : ds.value())
            if (d.subject == DecisionSubject::Patch && !d.candidate.empty()) {
                decisionOf[d.candidate] = d;
                historyOf[d.candidate].push_back(d);
            }
    }
    std::vector<std::string> roleOrder;
    std::map<std::string, std::vector<OutputLine>> byRole;
    for (const auto& t : v.tasks) {
        auto note = [&](const std::string& what, const std::string& code) { out.notes.push_back("task " + t.key + ": " + what + " could not be read (" + code + ")"); };
        std::map<std::string, Rebased> rebased;
        {
            auto rd = song.store().read();
            if (!rd.ok()) return rd.error();
            auto evs = rd.value()->eventsFor(t.record.id.str());
            if (!evs.ok()) return evs.error();
            for (const auto& e : evs.value()) {
                if (e.kind == kCandidateRebasedEvent) {
                    auto p = Json::parse(e.payload);
                    if (!p.ok()) {
                        note("a rebase record", "orch.conflict.json");
                        continue;
                    }
                    rebased[p.value()["record"].asString()] = {p.value()["rebasedRecord"].asString(), p.value()["checkedRevision"].asString()};
                } else if (e.kind == kTaskResultEventKind) {
                    auto p = Json::parse(e.payload);
                    if (!p.ok() || !p.value()["outcome"].isString()) {
                        note("a result outcome record", "orch.summary.record");
                        continue;
                    }
                    const std::string o = p.value()["outcome"].asString();
                    if (o == "accepted") continue;  // accepted results are stored as candidates
                    ResultOutcomeLine r{t.key, t.record.role, o, {}};
                    for (const auto& i : p.value()["issues"].asArray()) r.issueCodes.push_back(i["code"].asString());
                    (o == "quarantined" ? out.quarantined : out.summarized)++;
                    out.results.push_back(std::move(r));
                }
            }
        }
        std::map<std::string, std::string> conflictOf;
        if (auto cr = conflictRecords(song.store(), t.record.id); cr.ok()) {
            for (const auto& c : cr.value()) conflictOf[c.record] = conflictText(c);
        } else {
            note("recorded conflicts", cr.error().code);
        }
        std::map<std::string, std::string> staleOf;
        if (auto sl = staleLabels(song.store(), t.record.id); sl.ok()) {
            for (const auto& l : sl.value())
                if (l.kind == InvalidationSubject::Kind::Candidate) staleOf[l.record] = staleText(l);
        } else {
            note("stale labels", sl.error().code);
        }
        std::string cancelReason;
        bool cancelled = t.state == TaskState::Cancelled;
        if (cancelled)
            for (const auto& h : t.history)
                if (h.to == TaskState::Cancelled) cancelReason = h.reason;
        auto cands = listCandidates(song, t.record.id);
        if (!cands.ok()) {
            note("stored candidates", cands.error().code);
            continue;
        }
        for (const auto& c : cands.value()) {
            OutputLine l;
            l.record = c.recordHash;
            l.task = t.record.id;
            l.taskKey = t.key;
            l.role = c.record.provenance.role;
            l.provider = providerLabel(c.record.provenance);
            l.mock = c.record.provenance.mock;
            l.candidateRevision = c.record.candidateRevision;
            l.candidateBranch = c.record.candidateBranch;
            l.patchHash = c.record.patchHash;
            l.createdAt = c.record.createdAt;
            std::vector<std::pair<WithdrawnCause, std::string>> causes;
            if (auto it = rebased.find(c.recordHash); it != rebased.end())
                causes.push_back({WithdrawnCause::Superseded, "superseded by candidate " + shortHash(it->second.successor) + " on version " + it->second.checked});
            if (auto it = conflictOf.find(c.recordHash); it != conflictOf.end()) causes.push_back({WithdrawnCause::Conflict, it->second});
            if (auto it = staleOf.find(c.recordHash); it != staleOf.end()) causes.push_back({WithdrawnCause::Stale, it->second});
            if (cancelled) causes.push_back({WithdrawnCause::TaskCancelled, cancelReason});
            auto alsoText = [](WithdrawnCause k, const std::string& r) {
                switch (k) {
                    case WithdrawnCause::Superseded: return "also " + r;
                    case WithdrawnCause::Conflict: return "also a recorded conflict: " + r;
                    case WithdrawnCause::Stale: return "also labelled stale: " + r;
                    case WithdrawnCause::TaskCancelled: return "also its task was cancelled" + (r.empty() ? std::string() : ": " + r);
                    case WithdrawnCause::None: break;
                }
                return std::string();
            };
            std::size_t firstAlso = 0;
            if (auto it = decisionOf.find(c.recordHash); it != decisionOf.end()) {
                const auto& d = it->second;
                l.outcome = outcomeOf(d.choice);
                const auto& hist = historyOf[c.recordHash];
                for (std::size_t i = 0; i + 1 < hist.size(); ++i) l.earlier.push_back(earlierOf(hist[i]));
                if (d.choice == DecisionChoice::Approve) l.resultRevision = d.resultRevision;
                l.reason = d.rationale;
            } else if (!causes.empty()) {
                l.outcome = OutputOutcome::Withdrawn;
                l.cause = causes[0].first;
                l.reason = causes[0].second;
                firstAlso = 1;
            } else {
                l.outcome = OutputOutcome::Waiting;
            }
            for (std::size_t i = firstAlso; i < causes.size(); ++i) l.also.push_back(alsoText(causes[i].first, causes[i].second));
            if (l.reason.empty()) l.reason = kNoReasonRecorded;
            for (const auto& [original, r] : rebased)
                if (r.successor == c.recordHash) {
                    l.supersedes = original;
                    if (auto od = decisionOf.find(original); od != decisionOf.end()) l.supersededDecision = earlierOf(od->second);
                    break;
                }
            if (auto an = candidateAnnotation(song, c.recordHash); an.ok()) {
                if (an.value() && !an.value()->content.note.empty()) {
                    l.note = an.value()->content.note;
                    l.bars = barMarkers(*l.note);
                }
            } else {
                note("an annotation", an.error().code);
            }
            auto rat = candidateRationale(song, c.recordHash);
            if (rat.ok() && rat.value() && !rat.value()->summary.empty()) l.summary = rat.value()->summary;
            else if (!rat.ok()) note("a recorded summary", rat.error().code);
            switch (l.outcome) {
                case OutputOutcome::Accepted: ++out.accepted; break;
                case OutputOutcome::Rejected: ++out.rejected; break;
                case OutputOutcome::RevisionRequested: ++out.revisionRequested; break;
                case OutputOutcome::Withdrawn: ++out.withdrawn; break;
                case OutputOutcome::Waiting: ++out.waiting; break;
            }
            if (!byRole.count(l.role)) roleOrder.push_back(l.role);
            byRole[l.role].push_back(std::move(l));
        }
    }
    for (const auto& r : roleOrder)
        for (auto& l : byRole[r]) out.lines.push_back(std::move(l));
    return out;
}

Result<std::size_t> verifyArtifacts(ws::WorkspaceService& song, const ResultSummary& summary) {
    std::size_t n = 0;
    for (const auto& l : summary.lines) {
        auto c = loadCandidate(song, l.record);
        if (!c.ok()) return c.error();
        if (c.value().record.candidateRevision != l.candidateRevision || c.value().record.patchHash != l.patchHash)
            return Error{"orch.summary.artifact", "a stored artifact does not match its summary line"};
        ++n;
    }
    return n;
}

}  // namespace mg::orch
