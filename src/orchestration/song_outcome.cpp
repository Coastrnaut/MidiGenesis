// How a full song ended (MG-4432, MG-1370, MG-1592): the parts that are missing, the bar ranges left empty, and the sentences and JSON
// fields that the compose command, the song tool and the stored report share.
// Contract of the paused work: specs/1592-mg-1592-role-orchestration-musician-interact/contracts/paused-work.md.
#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/fullsong_records.h"

namespace mg::orch {

namespace {

const char* reasonText(const std::string& reason) {
    if (reason == missing::kInvalid) return "no valid result after the allowed tries";
    if (reason == missing::kClash) return "held back, it clashes with another part";
    if (reason == missing::kBudget) return "the budget is used up";
    if (reason == missing::kCancelled) return "cancelled";
    if (reason == missing::kNoNotes) return "the answers had no notes";
    if (reason == missing::kRefused) return "the AI service declined the request";
    if (reason == missing::kNotAsked) return "not written, the song stopped before";
    if (reason == missing::kDraftMoved) return "finished, but the draft was changed meanwhile; kept as a candidate";
    return "the request failed";
}

std::string counted(std::size_t n, const std::string& one, const std::string& many) { return std::to_string(n) + " " + (n == 1 ? one : many); }

std::size_t trackCount(const std::vector<MissingPart>& parts) {
    std::set<std::string> names;
    for (const auto& p : parts) names.insert(p.track);
    return names.size();
}

std::string joinedRanges(const std::vector<const MissingPart*>& parts) {
    std::vector<std::pair<int, int>> ranges;
    for (const auto* p : parts) {
        if (!ranges.empty() && p->fromBar == ranges.back().second + 1)
            ranges.back().second = p->toBar;
        else
            ranges.emplace_back(p->fromBar, p->toBar);
    }
    std::string out;
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        if (i > 0) out += i + 1 == ranges.size() ? " and " : ", ";
        out += std::to_string(ranges[i].first) + "-" + std::to_string(ranges[i].second);
    }
    return out;
}

// MG-4933: "bar 5", "bars 5-8", "bars 5-6 and 8" for the bars that held-back parts share with the other part.
std::string sharedBars(const std::vector<const MissingPart*>& parts) {
    std::set<int> bars;
    for (const auto* p : parts) bars.insert(p->clashBars.begin(), p->clashBars.end());
    std::vector<std::pair<int, int>> ranges;
    for (int b : bars) {
        if (!ranges.empty() && b == ranges.back().second + 1)
            ranges.back().second = b;
        else
            ranges.emplace_back(b, b);
    }
    std::string out = bars.size() == 1 ? "bar " : "bars ";
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        if (i > 0) out += i + 1 == ranges.size() ? " and " : ", ";
        out += std::to_string(ranges[i].first);
        if (ranges[i].second != ranges[i].first) out += "-" + std::to_string(ranges[i].second);
    }
    return out;
}

Json partsJson(const std::vector<MissingPart>& parts) {
    Json out = Json::array();
    for (const auto& p : parts) {
        Json o = Json::object();
        o["track"] = p.track;
        o["section"] = p.section;
        o["from_bar"] = p.fromBar;
        o["to_bar"] = p.toBar;
        o["reason"] = p.reason;
        o["paused"] = isPausedReason(p.reason);
        o["code"] = p.code;
        if (!p.clashBars.empty()) {  // MG-4933: only then, so every other part keeps its bytes
            o["clash_with"] = p.clashWith;
            Json bars = Json::array();
            for (int b : p.clashBars) bars.push(Json(static_cast<std::int64_t>(b)));
            o["clash_bars"] = bars;
        }
        out.push(o);
    }
    return out;
}

}  // namespace

bool isPausedReason(const std::string& reason) { return reason == missing::kBudget || reason == missing::kCancelled; }

std::vector<MissingPart> pausedParts(const FullSongReport& report) {
    std::vector<MissingPart> out;
    for (const auto& p : report.missing)
        if (isPausedReason(p.reason)) out.push_back(p);
    return out;
}

std::vector<MissingPart> failedParts(const FullSongReport& report) {
    std::vector<MissingPart> out;
    for (const auto& p : report.missing)
        if (!isPausedReason(p.reason)) out.push_back(p);
    return out;
}

std::string missingReasonFor(JobOutcome outcome, const std::string& code) {
    if (code == kDraftMovedCode) return missing::kDraftMoved;  // MG-5362
    switch (outcome) {
        case JobOutcome::Conflict: return missing::kClash;
        case JobOutcome::Quarantined: return missing::kInvalid;
        case JobOutcome::BudgetExhausted: return missing::kBudget;
        case JobOutcome::Cancelled: return code == kSongStoppedCode ? missing::kNotAsked : missing::kCancelled;
        case JobOutcome::Merged:
        case JobOutcome::Analysis: return missing::kNoNotes;
        case JobOutcome::Failed: break;
    }
    if (code == kSongRefusedCode) return missing::kRefused;
    return code.rfind("ingest.", 0) == 0 ? missing::kInvalid : missing::kFailed;
}

MissingPart missingPartOf(const StudyWindow& window, const std::string& section, const JobReport& job, const std::vector<StudyWindow>& windows) {
    const std::string code = job.errorCode.empty() ? job.conflictKind : job.errorCode;
    MissingPart p{window.key, window.track, section, window.fromBar, window.toBar, missingReasonFor(job.outcome, code), code};
    if (job.contextBars.empty()) return p;
    p.clashBars = job.contextBars;
    for (const auto& w : windows)
        if (w.key == job.conflictWith) p.clashWith = w.track;
    return p;
}

SongOutcome songOutcome(const FullSongReport& report) {
    if (report.stop) return SongOutcome::Stopped;
    if (report.stageFailure) return SongOutcome::Incomplete;  // MG-1457
    if (report.missing.empty()) return SongOutcome::Complete;
    return failedParts(report).empty() ? SongOutcome::Paused : SongOutcome::Incomplete;
}

std::string_view songOutcomeName(SongOutcome outcome) {
    switch (outcome) {
        case SongOutcome::Complete: return "complete";
        case SongOutcome::Incomplete: return "incomplete";
        case SongOutcome::Stopped: return "stopped";
        case SongOutcome::Paused: return "paused";
    }
    return "incomplete";
}

std::string songOutcomeSentence(const FullSongReport& report) {
    if (report.stop)
        return "The song stopped: the AI service declined the request for " + report.stop->track + ", bars " + std::to_string(report.stop->fromBar) +
               "-" + std::to_string(report.stop->toBar) + " (" + report.stop->code + "). Nothing more was sent; what was written before is kept.";
    if (songOutcome(report) == SongOutcome::Complete) return "The song is complete.";
    if (songOutcome(report) == SongOutcome::Paused) {
        const bool budget = std::any_of(report.missing.begin(), report.missing.end(), [](const MissingPart& p) { return p.reason == missing::kBudget; });
        return std::string("The song is paused: ") + (budget ? "the budget is used up" : "it was cancelled") + ". " +
               counted(report.missing.size(), "bar range is", "bar ranges are") + " not written yet; what was written is kept. To finish it, compose again" +
               (budget ? " with a higher limit." : ".");
    }
    if (report.stageFailure)
        return "The song is not complete: the " + report.stageFailure->stage + " stage failed (" + report.stageFailure->code + "). What was written before is kept.";
    return "The song is not complete: " + counted(report.missing.size(), "bar range is", "bar ranges are") + " missing in " +
           counted(trackCount(report.missing), "track", "tracks") + ".";
}

namespace {

std::vector<std::string> partLines(const std::vector<MissingPart>& parts) {
    std::vector<std::string> out;
    std::vector<bool> done(parts.size(), false);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (done[i]) continue;
        const MissingPart& first = parts[i];
        std::vector<const MissingPart*> same;
        for (std::size_t j = i; j < parts.size(); ++j) {
            const MissingPart& p = parts[j];
            if (done[j] || p.track != first.track || p.reason != first.reason || p.code != first.code || p.clashWith != first.clashWith ||
                p.clashBars.empty() != first.clashBars.empty())
                continue;
            done[j] = true;
            same.push_back(&p);
        }
        const std::string reason = first.clashBars.empty() ? std::string(reasonText(first.reason))
                                                           : "held back, it clashes with " + (first.clashWith.empty() ? "another part" : first.clashWith) +
                                                                 " in " + sharedBars(same);
        out.push_back(first.track + ", bars " + joinedRanges(same) + ": " + reason + (first.code.empty() ? "" : " (" + first.code + ")"));
    }
    return out;
}

}  // namespace

std::vector<std::string> missingPartLines(const FullSongReport& report) { return partLines(report.missing); }

std::vector<std::string> sectionLines(const FullSongReport& report) {
    std::vector<std::string> out;
    for (const auto& s : report.sections) {
        std::string line = s.label + " (bars " + std::to_string(s.fromBar) + "-" + std::to_string(s.toBar) + "): " + std::to_string(s.written) + " of " +
                           counted(s.planned, "range", "ranges") + " written";
        if (s.paused > 0) line += ", " + std::to_string(s.paused) + " paused";
        if (s.failed > 0) line += ", " + std::to_string(s.failed) + " failed";
        if (s.empty > 0) line += ", " + std::to_string(s.empty) + " left empty";
        out.push_back(line + (s.draftBranch.empty() ? "; no draft yet" : "; draft " + s.draftBranch));
    }
    return out;
}

std::vector<std::string> songOutcomeDetails(const FullSongReport& report, bool statesShown) {
    std::vector<std::string> out;
    const auto shown = [&](const MissingPart& p) {  // MG-3020: windowStateLines has a line for it
        return statesShown && std::any_of(report.windows.begin(), report.windows.end(), [&](const WindowReport& w) {
            return w.window.key == p.key && !windowAccepted(w) && !nothingPlanned(w);
        });
    };
    auto failed = failedParts(report), paused = pausedParts(report);
    std::erase_if(failed, shown);
    std::erase_if(paused, shown);
    for (const auto& line : partLines(failed)) out.push_back("missing: " + line);
    for (const auto& line : partLines(paused)) out.push_back("paused: " + line);
    for (const auto& line : leftEmptyLines(report)) out.push_back("empty: " + line);
    if (songOutcome(report) != SongOutcome::Complete)
        for (const auto& line : sectionLines(report)) out.push_back("section: " + line);
    return out;
}

// MG-3020: the states of the record (windowAttemptState) in words.
std::vector<std::string> windowStateLines(const FullSongReport& report, const std::vector<RemainingWindow>& listedAbove) {
    std::size_t accepted = 0, attempted = 0, never = 0, nothing = 0, unknown = 0;
    std::vector<std::string> out(1);
    for (const auto& w : report.windows) {
        if (nothingPlanned(w)) {
            ++nothing;
            continue;
        }
        const WindowState s = windowAttemptState(w, kNoRequestLog, report.timeStop ? &*report.timeStop : nullptr);
        if (s.state == WindowAttemptState::Accepted) {
            ++accepted;
            continue;
        }
        const bool tried = s.state == WindowAttemptState::Attempted, untold = s.state == WindowAttemptState::Unknown;
        ++(tried ? attempted : untold ? unknown : never);
        if (std::any_of(listedAbove.begin(), listedAbove.end(), [&](const RemainingWindow& r) { return r.key == w.window.key; })) continue;
        std::string why;
        if (untold) why = "it isn't recorded whether a request was sent";
        else if (tried) why = reasonText(missingReasonFor(w.outcome, w.errorCode));
        else if (s.notSentReason == "time_stop") why = "the time limit was reached";
        else if (s.notSentReason == "budget") why = reasonText(missing::kBudget);
        else if (s.notSentReason == "cancel") why = reasonText(missing::kCancelled);
        else if (s.notSentReason == "halt") why = reasonText(missing::kNotAsked);
        else why = "refused before it was sent";
        out.push_back(std::string(tried ? "attempted: " : untold ? "unknown: " : "never attempted: ") + w.window.track + ", bars " + std::to_string(w.window.fromBar) + "-" +
                      std::to_string(w.window.toBar) + ": " + why + (w.errorCode.empty() ? "" : " (" + w.errorCode + ")"));
    }
    out[0] = "parts: " + std::to_string(accepted) + " accepted, " + std::to_string(attempted) + " attempted, " + std::to_string(never) + " never attempted" +
             (unknown > 0 ? ", " + std::to_string(unknown) + " unknown" : "") + (nothing > 0 ? ", " + std::to_string(nothing) + " with nothing to write" : "");
    return out;
}

std::vector<std::string> composeDetailLines(const FullSongReport& report, const std::vector<RemainingWindow>& listedAbove) {
    std::vector<std::string> out = windowStateLines(report, listedAbove);
    for (auto& line : songOutcomeDetails(report, true)) out.push_back(std::move(line));
    return out;
}

bool composeCancelled(const FullSongReport& report) {
    return report.cancelStop || report.critiqueStop == kCancelStopCritique || report.critiqueStop == kCancelDuringCritique;
}

void addComposeStop(Json& out, const FullSongReport& report) {
    out["windows"] = windowOutcomesJson(report.windows, kNoRequestLog, report.timeStop ? &*report.timeStop : nullptr);
    if (composeCancelled(report)) out["cancelled"] = true;
    if (report.timeStop) out["time_stop"] = true;  // MG-1631: the record itself is report.time_stop
}

std::vector<std::string> leftEmptyLines(const FullSongReport& report) {
    std::vector<std::string> out;
    for (const auto& p : report.leftEmpty)
        out.push_back(p.track + ", bars " + std::to_string(p.fromBar) + "-" + std::to_string(p.toBar) + ": left empty by a valid answer");
    return out;
}

void addSongOutcome(Json& out, const FullSongReport& report) {
    out["outcome"] = std::string(songOutcomeName(songOutcome(report)));
    out["complete"] = songOutcome(report) == SongOutcome::Complete;
    out["missing_parts"] = partsJson(report.missing);
    out["left_empty"] = partsJson(report.leftEmpty);
    Json stop;
    if (report.stop) {
        stop = Json::object();
        stop["track"] = report.stop->track;
        stop["from_bar"] = report.stop->fromBar;
        stop["to_bar"] = report.stop->toBar;
        stop["code"] = report.stop->code;
    }
    out["stopped_at"] = stop;
    Json sections = Json::array();
    for (const auto& s : report.sections) {
        Json o = Json::object();
        o["label"] = s.label;
        o["from_bar"] = s.fromBar;
        o["to_bar"] = s.toBar;
        o["planned"] = static_cast<std::int64_t>(s.planned);
        o["written"] = static_cast<std::int64_t>(s.written);
        o["paused"] = static_cast<std::int64_t>(s.paused);
        o["failed"] = static_cast<std::int64_t>(s.failed);
        o["empty"] = static_cast<std::int64_t>(s.empty);
        o["draft_branch"] = s.draftBranch;
        sections.push(o);
    }
    out["sections"] = sections;
}

}  // namespace mg::orch
