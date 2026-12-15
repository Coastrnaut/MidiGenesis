// MG-3596 (design v2 F2): the repair loop over the chart_patch path. At most 2 attempts in total; it stops on no
// progress, cancel, an uncertain or a failed dispatch, and never resends or switches transport. Only the last valid
// candidate stays kept. Contract: specs/3596-mg-3596-chart-patch/contracts/chart-patch.md (plan decision 10).
#include <algorithm>
#include <iterator>
#include <map>

#include "chart_patch_internal.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/workspace/chart_project.h"

namespace mg::orch::chartpatch {

namespace cp = ws::chartproj;
using chart::Dialect;

const char* dispatchStatusName(DispatchStatus s) {
    switch (s) {
        case DispatchStatus::Ok: return "ok";
        case DispatchStatus::Uncertain: return "uncertain";
        case DispatchStatus::Failed: return "failed";
        case DispatchStatus::Cancelled: return "cancelled";
    }
    return "failed";
}

namespace {

std::vector<chart::Diagnostic> errorsOf(std::string_view text, Dialect dialect) {
    std::vector<chart::Diagnostic> out;
    for (const auto& d : chart::checkChart(text, dialect).findings)
        if (d.severity == chart::Severity::Error) out.push_back(d);
    return out;
}

// One code fence around the reply is removed; nothing else is changed.
std::string stripFence(const std::string& reply) {
    std::string s = chart::py::strip(reply);
    if (s.rfind("```", 0) != 0) return reply;
    const auto first = s.find('\n');
    if (first == std::string::npos) return std::string();
    s = s.substr(first + 1);
    const auto last = s.rfind("```");
    if (last != std::string::npos && chart::py::strip(s.substr(last)) == "```") s = s.substr(0, last);
    return s;
}

bool subsetOf(const std::vector<std::string>& a, const std::vector<std::string>& b) {  // sorted multisets
    return std::includes(b.begin(), b.end(), a.begin(), a.end());
}

}  // namespace

std::string repairRequestText(std::string_view text, Dialect dialect, const Composition& score, int attempt,
                              const std::vector<chart::Diagnostic>& errors, std::vector<BlockRef>* sentBlocks) {
    std::string r = "MG Chart repair request (" + std::string(kRepairSchema) + "), attempt " + std::to_string(attempt) + " of " +
                    std::to_string(kMaxRepairAttempts) + ". Dialect: " + chart::dialectName(dialect) + ".\n\n";
    r += "Errors found by chart.check (line: code: message):\n";
    for (const auto& d : errors)
        r += (d.songLevel || d.span.line == 0 ? std::string("song") : "line " + std::to_string(d.span.line)) + ": " + d.code + ": " + d.message + "\n";
    r += "\nLanes (id: name, channel):\n";
    for (const auto& t : score.tracks) r += std::to_string(t.id) + ": " + t.name + ", channel " + std::to_string(t.channel + 1) + "\n";
    const auto blocks = blocksOf(text, dialect);
    std::vector<BlockRef> sent;
    r += "\nBlocks that hold the errors:\n";
    for (const auto& b : blocks) {
        const bool holds = std::any_of(errors.begin(), errors.end(), [&](const chart::Diagnostic& d) {
            return !d.songLevel && d.span.line >= b.firstLine && d.span.line <= b.lastLine;
        });
        if (!holds) continue;
        sent.push_back(b.ref);
        r += "--- " + b.ref.kind + " " + b.ref.name + " (lines " + std::to_string(b.firstLine) + "-" + std::to_string(b.lastLine) + ")\n";
        r += blockText(text, b) + "\n--- end\n";
    }
    r += "\nAnswer with exactly one corrected block from the list above, its PAT or SECTION line included, and nothing else. "
         "Change only what the errors need.\n";
    if (sentBlocks) *sentBlocks = sent;
    return r;
}

Json repairChart(ws::WorkspaceService& service, CandidateFlow& flow, const RepairTransport& transport, const RepairOptions& options) {
    Json rec = Json::object();
    rec["schema"] = Json(kRepairSchema);
    rec["attempts"] = Json::array();
    rec["candidate"] = Json("");
    rec["refusals"] = Json::array();
    Json errorsJ = Json::object();
    const auto finish = [&](const char* outcome) {
        rec["outcome"] = Json(outcome);
        rec["errors"] = errorsJ;
        return rec;
    };
    const auto refuse = [&](const std::string& code, const std::string& message) {
        Json x = Json::object();
        x["code"] = Json(code);
        x["message"] = Json(message);
        rec["refusals"].push(x);
        return finish("refused");
    };
    auto head = service.snapshot(options.branch);
    if (!head.ok()) return refuse(head.error().code, head.error().message);
    const ws::Snapshot snap = head.value();
    const Composition& base = snap.envelope.score;
    auto src = cp::chartSourceOf(base);
    if (!src.ok()) return refuse(src.error().code, src.error().message);
    const std::string text = std::move(src).take();
    const auto d = base.metadata.find(cp::kDialectKey);
    const auto dialect = d == base.metadata.end() ? std::nullopt : chart::dialectFromName(d->second);
    if (!dialect) return refuse("chart.project.no_source", "the version names no MG Chart dialect");
    auto rebuilt = detail::buildText(base, text);
    if (!rebuilt.ok() || !detail::sameMusic(base, rebuilt.value().score))
        return refuse("chart.patch.source_stale", "the song holds edits its chart text does not carry; refresh the chart first (MG-3595)");
    std::vector<chart::Diagnostic> startErrors = errorsOf(text, *dialect);
    errorsJ["start"] = Json(static_cast<int>(startErrors.size()));
    errorsJ["end"] = Json(static_cast<int>(startErrors.size()));
    if (startErrors.empty()) {
        Json x = Json::object();
        x["code"] = Json("chart.repair.nothing_to_repair");
        x["message"] = Json("chart.check finds no error; nothing is sent");
        rec["refusals"].push(x);
        return finish("nothing_to_repair");
    }
    detail::Scope all;
    for (const auto& t : base.tracks) all.lanes.push_back(t.id);
    std::sort(all.lanes.begin(), all.lanes.end());
    all.begin = 0;
    all.end = detail::kSongEnd;
    const std::set<std::string> allFields = {"articulation", "controls", "length", "notes", "pitch", "start", "velocity"};
    std::string working = text;
    std::vector<detail::Replaced> replaced;
    std::size_t prevCount = startErrors.size();  // errors of the working text
    std::string last;
    const char* outcome = "attempts_used";
    for (int attempt = 1; attempt <= kMaxRepairAttempts; ++attempt) {
        Json att = Json::object();
        att["n"] = Json(attempt);
        att["errors_before"] = Json(static_cast<int>(prevCount));
        if (options.cancelled && options.cancelled()) {
            att["status"] = Json("cancelled");
            rec["attempts"].push(att);
            outcome = "cancelled";
            break;
        }
        std::vector<BlockRef> sent;
        const auto errs = errorsOf(working, *dialect);
        const std::string request = repairRequestText(working, *dialect, base, attempt, errs, &sent);
        if (sent.empty()) {
            if (attempt == 1) return refuse("chart.repair.no_block", "every error lies outside a PAT or SECTION block; a block patch cannot repair it");
            outcome = "no_progress";
            break;
        }
        att["request_sha256"] = Json(sha256Hex(request));
        const Dispatch dispatch = transport(request);  // sent once; never again
        att["status"] = Json(dispatchStatusName(dispatch.status));
        if (dispatch.status != DispatchStatus::Ok) {
            rec["attempts"].push(att);
            outcome = dispatch.status == DispatchStatus::Uncertain ? "uncertain" : dispatch.status == DispatchStatus::Cancelled ? "cancelled" : "failed";
            break;
        }
        att["reply_sha256"] = Json(sha256Hex(dispatch.reply));
        const auto refuseAttempt = [&](const std::string& code, const std::string& message) {
            att["verdict"] = Json("refused");
            Json rs = Json::array();
            Json x = Json::object();
            x["code"] = Json(code);
            x["message"] = Json(message);
            rs.push(x);
            att["refusals"] = rs;
            att["errors_after"] = Json(static_cast<int>(prevCount));
            rec["attempts"].push(att);
        };
        if (chart::py::strip(dispatch.reply).empty() || dispatch.reply.size() > options.replyLimit) {
            refuseAttempt("chart.repair.reply", dispatch.reply.size() > options.replyLimit ? "the reply is over the size limit" : "the reply is empty");
            outcome = "no_progress";
            break;
        }
        const std::string fragment = stripFence(dispatch.reply);
        auto one = singleBlock(fragment, *dialect, nullptr);
        if (!one.ok() || std::find(sent.begin(), sent.end(), one.value().ref) == sent.end()) {
            refuseAttempt("chart.repair.reply", one.ok() ? "the reply's block " + one.value().ref.kind + " " + one.value().ref.name + " was not sent"
                                                         : one.error().message);
            outcome = "no_progress";
            break;
        }
        const BlockRef ref = one.value().ref;
        att["block"] = Json(ref.kind + " " + ref.name);
        auto ob = findBlock(working, *dialect, ref);
        if (!ob.ok()) {
            refuseAttempt(ob.error().code, ob.error().message);
            outcome = "no_progress";
            break;
        }
        const std::string trial = spliceBlock(working, ob.value(), fragment);
        std::vector<detail::Replaced> trialReplaced = replaced;
        if (std::none_of(trialReplaced.begin(), trialReplaced.end(), [&](const detail::Replaced& r) { return r.ref == ref; })) {
            auto hb = findBlock(text, *dialect, ref);
            if (!hb.ok()) {
                refuseAttempt(hb.error().code, hb.error().message);
                outcome = "no_progress";
                break;
            }
            trialReplaced.push_back({ref, sha256Hex(blockText(text, hb.value())), {}});
        }
        for (auto& r : trialReplaced) {
            auto nb = findBlock(trial, *dialect, r.ref);
            r.newSha = nb.ok() ? sha256Hex(blockText(trial, nb.value())) : std::string();
        }
        auto staged = detail::stageText(service, flow, snap, text, trial, trialReplaced, all, allFields, CandidateSource::AiVerb, "chart.repair",
                                        "chart repair, attempt " + std::to_string(attempt));
        att["verdict"] = Json(staged.result.verdict);
        Json rs = Json::array();
        for (const auto& e : staged.result.refusals) {
            Json x = Json::object();
            x["code"] = Json(e.code);
            x["message"] = Json(e.message);
            rs.push(x);
        }
        att["refusals"] = rs;
        Json codes = Json::array();
        for (const auto& k : staged.resultKeys) codes.push(Json(k.substr(0, k.find('|'))));
        att["codes"] = codes;
        // progress (attempt-local, in the working text's frame): the trial adds no error the working text did not have and
        // fixes at least one; never a count alone. stageText has already refused any error the head did not have.
        const auto wb = findBlock(working, *dialect, ref), tb = findBlock(trial, *dialect, ref);
        std::vector<std::string> keysW, keysT;
        if (wb.ok() && tb.ok()) {
            keysW = detail::errorKeys(working, *dialect, {{wb.value().firstLine, wb.value().lastLine}}, {0}, nullptr);
            const int shift = (tb.value().lastLine - tb.value().firstLine) - (wb.value().lastLine - wb.value().firstLine);
            keysT = detail::errorKeys(trial, *dialect, {{tb.value().firstLine, tb.value().lastLine}}, {shift}, nullptr);
        }
        att["errors_after"] = Json(static_cast<int>(staged.result.verdict == "staged" ? keysT.size() : prevCount));
        const bool progress = staged.result.verdict == "staged" && wb.ok() && tb.ok() && subsetOf(keysT, keysW) && keysT != keysW;
        att["progress"] = Json(progress);
        if (!progress) {
            if (staged.result.verdict == "staged") (void)flow.discard(staged.result.candidate);
            rec["attempts"].push(att);
            outcome = "no_progress";
            break;
        }
        att["candidate"] = Json(staged.result.candidate);
        rec["attempts"].push(att);
        if (!last.empty()) (void)flow.discard(last);
        last = staged.result.candidate;
        working = trial;
        replaced = trialReplaced;
        prevCount = keysT.size();
        errorsJ["end"] = Json(static_cast<int>(prevCount));
        if (prevCount == 0) {
            outcome = "repaired";
            break;
        }
    }
    rec["candidate"] = Json(last);  // "" when none is kept
    return finish(outcome);
}

}  // namespace mg::orch::chartpatch
