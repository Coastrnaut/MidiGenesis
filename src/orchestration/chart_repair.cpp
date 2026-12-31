// MG-3596 (design v2 F2): the repair loop over the chart_patch path. At most 2 attempts in total; it stops on no
// progress, cancel, an uncertain or a failed dispatch, and never resends or switches transport. Only the last valid
// candidate stays kept. Contract: specs/3596-mg-3596-chart-patch/contracts/chart-patch.md (plan decision 10).
// MG-3597 adds the run events (a sent event committed before each send), the open-send refusal and its close, one byte
// budget per run and revisions on the same path (specs/3597-mg-3597-chart-repair-loop/contracts/repair-loop.md).
#include <cctype>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <set>
#include <iterator>
#include <map>

#include "chart_patch_internal.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::orch::chartpatch {

namespace cp = ws::chartproj;
using chart::Dialect;

const char* dispatchStatusName(DispatchStatus s) {
    switch (s) {
        case DispatchStatus::Ok: return "ok";
        case DispatchStatus::Uncertain: return "uncertain";
        case DispatchStatus::Failed: return "failed";
        case DispatchStatus::Cancelled: return "cancelled";
        case DispatchStatus::NotSent: return "not_sent";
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

// MG-4619 FR-008: a block's length as written: every number after a row's first word (a note or rest length) and every step of a
// grid word (".", "x", "X", "-"), so a refused pitch such as `Q4 4` still counts. Both blocks are measured the same way.
long long writtenLength(const std::string& block) {
    long long total = 0;
    for (const auto& line : chart::py::splitlines(block)) {
        std::istringstream words{std::string(chart::py::strip(line))};
        std::string w;
        bool first = true;
        while (words >> w) {
            if (first) {
                first = false;
                continue;
            }
            if (w[0] == '#') break;
            if (std::all_of(w.begin(), w.end(), [](unsigned char c) { return std::isdigit(c) != 0; }) && w.size() < 9) total += std::stoll(w);
            else if (std::all_of(w.begin(), w.end(), [](char c) { return c == '.' || c == 'x' || c == 'X' || c == '-'; })) total += static_cast<long long>(w.size());
        }
    }
    return total;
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

namespace {

// ---------------- MG-3597 run events ----------------

Status appendRunEvent(ws::WorkspaceService& service, const std::string& branchId, const char* kind, Json payload) {
    payload["schema"] = Json(kRepairEventSchema);
    auto eid = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, branchId, payload.dump(), ws::utcNow()}); !st.ok()) return st;
    return tx.value()->commit();
}

// "run/attempt" of every open send of the branch, oldest first: a sent event without an outcome, or whose outcome is
// uncertain or cancelled, and that the person has not closed.
// MG-5313: `whole` gets whether the entries were read to their end; only the side that sends refuses then.
Result<std::vector<std::string>> openSends(ws::WorkspaceService& service, const std::string& branchId, std::vector<std::string>* requestLeft = nullptr,
                                           Status* whole = nullptr) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->eventsFor(branchId);
    if (!evs.ok()) return evs.error();
    if (whole) *whole = rd.value()->whole();
    std::vector<std::string> sent;
    std::set<std::string> done, left;
    for (const auto& e : evs.value()) {
        if (e.kind != kRepairSentEvent && e.kind != kRepairOutcomeEvent) continue;
        auto p = Json::parse(e.payload);
        if (!p.ok()) continue;
        const std::string key = p.value()["run"].asString() + "/" + std::to_string(p.value()["attempt"].asInt());
        if (e.kind == kRepairSentEvent) {
            sent.push_back(key);
            continue;
        }
        // M1 (research F2: uncertain requests are never resent): an uncertain outcome, or a cancel after the send, leaves the
        // send open until the person closes it (uncertain_closed); every other outcome ends it.
        const std::string status = p.value()["status"].asString();
        if (status != "uncertain" && status != "cancelled") done.insert(key);
        else if (p.value()["request_left"].asBool(false)) left.insert(key);  // MG-4784
    }
    std::vector<std::string> open;
    for (const auto& k : sent)
        if (!done.count(k)) {
            open.push_back(k);
            if (requestLeft && left.count(k)) requestLeft->push_back(k);
        }
    return open;
}

std::string runId(const std::string& branchId, const std::string& revision, const char* kind) {
    static std::atomic<std::uint64_t> counter{0};
    return "rpr_" + sha256Hex(branchId + "|" + revision + "|" + kind + "|" + std::to_string(ws::utcNow().ms) + "|" + std::to_string(++counter)).substr(0, 16);
}

std::size_t utf8Chars(std::string_view s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

}  // namespace

Result<std::vector<std::string>> openRepairSends(ws::WorkspaceService& service, const std::string& branch, std::vector<std::string>* requestLeft,
                                                 Status* whole) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    return openSends(service, head.value().branch.id.str(), requestLeft, whole);
}

Result<Json> closeOpenSend(ws::WorkspaceService& service, const std::string& branch, const std::string& run, const ws::Actor& person) {
    using R = Result<Json>;
    if (person.kind != ws::ActorKind::User) return R::fail("candidate.person_only", "only the person closes an open send");
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    const std::string branchId = head.value().branch.id.str();
    auto open = openSends(service, branchId);
    if (!open.ok()) return open.error();
    Json closed = Json::array();
    for (const auto& k : open.value()) {
        const auto slash = k.rfind('/');
        if (k.substr(0, slash) != run) continue;
        Json o = Json::object();
        o["run"] = Json(run);
        o["attempt"] = Json(std::stoi(k.substr(slash + 1)));
        o["status"] = Json("uncertain_closed");
        o["closed_by"] = Json(person.label());
        if (auto st = appendRunEvent(service, branchId, kRepairOutcomeEvent, o); !st.ok()) return st.error();
        closed.push(Json(k));
    }
    if (closed.size() == 0) return R::fail("chart.repair.not_open", "run " + run + " has no send without an outcome");
    Json e = Json::object();
    e["run"] = Json(run);
    e["outcome"] = Json("uncertain_closed");
    if (auto st = appendRunEvent(service, branchId, kRepairEndedEvent, e); !st.ok()) return st.error();
    Json out = Json::object();
    out["schema"] = Json(kRepairSchema);
    out["run"] = Json(run);
    out["outcome"] = Json("uncertain_closed");
    out["closed"] = closed;
    return out;
}

std::string revisionRequestText(std::string_view text, Dialect dialect, const Composition& score, const Revision& revision) {
    std::string r = "MG Chart revision request (" + std::string(kRepairSchema) + "), attempt 1 of " + std::to_string(kMaxRepairAttempts) +
                    ". Dialect: " + chart::dialectName(dialect) + ".\n\nThe person asks:\n" + revision.instruction + "\n";
    r += "\nLanes (id: name, channel):\n";
    for (const auto& t : score.tracks) r += std::to_string(t.id) + ": " + t.name + ", channel " + std::to_string(t.channel + 1) + "\n";
    r += "\nBlocks to revise:\n";
    for (const auto& ref : revision.blocks) {
        auto b = findBlock(text, dialect, ref);
        if (!b.ok()) continue;
        r += "--- " + ref.kind + " " + ref.name + " (lines " + std::to_string(b.value().firstLine) + "-" + std::to_string(b.value().lastLine) + ")\n";
        r += blockText(text, b.value()) + "\n--- end\n";
    }
    r += "\nAnswer with the revised blocks from the list above, each at most once with its PAT or SECTION line, and nothing "
         "else: no SONG line, no other block, no END OF SONG. A whole new song is a separate take the person asks for.\n";
    return r;
}

Json repairChart(ws::WorkspaceService& service, CandidateFlow& flow, const RepairTransport& transport, const RepairOptions& options) {
    const bool revising = options.revision.has_value();
    Json rec = Json::object();
    rec["schema"] = Json(kRepairSchema);
    rec["kind"] = Json(revising ? "revision" : "repair");
    rec["run"] = Json("");
    rec["attempts"] = Json::array();
    rec["candidate"] = Json("");
    rec["refusals"] = Json::array();
    Json errorsJ = Json::object();
    const std::size_t maxReq = options.maxRequestBytes ? options.maxRequestBytes : kDefaultMaxRequestBytes;
    const std::size_t maxRep = options.maxReplyBytes ? options.maxReplyBytes : 2 * options.replyLimit;
    std::size_t resReq = 0, resRep = 0, actReq = 0, actRep = 0;
    std::string run, branchId;
    bool started = false;  // events are written once the checks before the first send have passed
    const auto finish = [&](const char* outcome) {
        rec["outcome"] = Json(outcome);
        rec["errors"] = errorsJ;
        Json b = Json::object();
        b["max_request_bytes"] = Json(static_cast<std::int64_t>(maxReq));
        b["max_reply_bytes"] = Json(static_cast<std::int64_t>(maxRep));
        b["reserved_request_bytes"] = Json(static_cast<std::int64_t>(resReq));
        b["reserved_reply_bytes"] = Json(static_cast<std::int64_t>(resRep));
        b["request_bytes"] = Json(static_cast<std::int64_t>(actReq));
        b["reply_bytes"] = Json(static_cast<std::int64_t>(actRep));
        rec["budget"] = b;
        if (started) {
            Json e = Json::object();
            e["run"] = Json(run);
            e["outcome"] = Json(outcome);
            e["attempts"] = Json(static_cast<int>(rec["attempts"].size()));
            e["request_bytes"] = b["request_bytes"];
            e["reply_bytes"] = b["reply_bytes"];
            e["candidate"] = rec["candidate"];
            if (auto st = appendRunEvent(service, branchId, kRepairEndedEvent, e); !st.ok()) {
                Json x = Json::object();
                x["code"] = Json(st.error().code);
                x["message"] = Json("the run's end could not be recorded: " + st.error().message);
                rec["refusals"].push(x);
            }
        }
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
    branchId = snap.branch.id.str();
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
    {
        Status whole = okStatus();
        auto open = openSends(service, branchId, nullptr, &whole);
        if (!open.ok()) return refuse(open.error().code, open.error().message);
        if (!open.value().empty())
            return refuse("chart.repair.open_send", "a request of run " + open.value().front() +
                                                        " may have been sent and has no outcome; nothing is sent until the person closes it");
        if (!whole.ok()) return refuse(whole.error().code, whole.error().message);  // MG-5313
    }
    std::vector<chart::Diagnostic> startErrors = errorsOf(text, *dialect);
    errorsJ["start"] = Json(static_cast<int>(startErrors.size()));
    errorsJ["end"] = Json(static_cast<int>(startErrors.size()));
    if (revising) {
        const Revision& rv = *options.revision;
        const std::size_t n = utf8Chars(rv.instruction);
        if (chart::py::strip(rv.instruction).empty() || n > kMaxRevisionChars)
            return refuse("chart.repair.request", "the instruction needs 1 to " + std::to_string(kMaxRevisionChars) + " characters");
        if (rv.blocks.empty() || rv.blocks.size() > kMaxRevisionBlocks)
            return refuse("chart.repair.request", "a revision names 1 to " + std::to_string(kMaxRevisionBlocks) + " blocks");
        for (std::size_t i = 0; i < rv.blocks.size(); ++i) {
            for (std::size_t j = 0; j < i; ++j)
                if (rv.blocks[j] == rv.blocks[i]) return refuse("chart.repair.request", "block " + rv.blocks[i].kind + " " + rv.blocks[i].name + " is named twice");
            auto b = findBlock(text, *dialect, rv.blocks[i]);
            if (!b.ok()) return refuse("chart.repair.request", b.error().message);
        }
    } else if (startErrors.empty()) {
        Json x = Json::object();
        x["code"] = Json("chart.repair.nothing_to_repair");
        x["message"] = Json("chart.check finds no error; nothing is sent");
        rec["refusals"].push(x);
        return finish("nothing_to_repair");
    }
    run = runId(branchId, snap.revision.id.str(), revising ? "revision" : "repair");
    rec["run"] = Json(run);
    started = true;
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
    bool revisionPending = revising;  // attempt 1 of a revision; a refusal for new errors only turns the next into a repair
    bool outcomeWriteFailed = false;  // L3: an outcome that could not be recorded stops the run as failed
    for (int attempt = 1; attempt <= kMaxRepairAttempts; ++attempt) {
        const bool revisionTurn = revisionPending && attempt == 1;
        Json att = Json::object();
        att["n"] = Json(attempt);
        att["kind"] = Json(revisionTurn ? "revision" : "repair");
        att["errors_before"] = Json(static_cast<int>(prevCount));
        if (options.cancelled && options.cancelled()) {
            att["status"] = Json("cancelled");
            rec["attempts"].push(att);
            outcome = "cancelled";
            break;
        }
        std::vector<BlockRef> sent;
        std::string request;
        if (revisionTurn) {
            request = revisionRequestText(working, *dialect, base, *options.revision);
            sent = options.revision->blocks;
        } else {
            const auto errs = errorsOf(working, *dialect);
            request = repairRequestText(working, *dialect, base, attempt, errs, &sent);
            if (sent.empty()) {
                if (attempt == 1) return refuse("chart.repair.no_block", "every error lies outside a PAT or SECTION block; a block patch cannot repair it");
                outcome = "no_progress";
                break;
            }
        }
        att["request_sha256"] = Json(sha256Hex(request));
        // FR-004: reserve this send's request bytes and the reply limit; over either maximum nothing is sent.
        if (resReq + request.size() > maxReq || resRep + options.replyLimit > maxRep) {
            att["status"] = Json("not_sent");
            att["budget"] = Json(resReq + request.size() > maxReq ? "request" : "reply");
            rec["attempts"].push(att);
            outcome = "budget";
            break;
        }
        resReq += request.size();
        resRep += options.replyLimit;
        Json reserved = Json::object();
        reserved["request_bytes"] = Json(static_cast<std::int64_t>(request.size()));
        reserved["reply_bytes"] = Json(static_cast<std::int64_t>(options.replyLimit));
        att["reserved"] = reserved;
        if (options.confirm && !options.confirm(request)) {  // MG-3602: the person declined this send's preview
            att["status"] = Json("declined");
            rec["attempts"].push(att);
            outcome = "declined";
            break;
        }
        {
            Json e = Json::object();
            e["run"] = Json(run);
            e["attempt"] = Json(attempt);
            e["kind"] = att["kind"];
            e["base_revision"] = Json(snap.revision.id.str());
            e["request_sha256"] = att["request_sha256"];
            e["request_bytes"] = reserved["request_bytes"];
            e["reserved_reply_bytes"] = reserved["reply_bytes"];
            if (auto st = appendRunEvent(service, branchId, kRepairSentEvent, e); !st.ok()) {  // durable before the send
                att["status"] = Json("not_sent");
                rec["attempts"].push(att);
                Json x = Json::object();
                x["code"] = Json(st.error().code);
                x["message"] = Json("the send could not be recorded, so nothing is sent: " + st.error().message);
                rec["refusals"].push(x);
                outcome = "failed";
                break;
            }
        }
        const Dispatch dispatch = transport(request);  // sent once; never again
        const bool sentOut = dispatch.status != DispatchStatus::NotSent;  // MG-4740
        if (sentOut) actReq += request.size();
        att["status"] = Json(dispatchStatusName(dispatch.status));
        Json actual = Json::object();
        actual["request_bytes"] = Json(static_cast<std::int64_t>(sentOut ? request.size() : 0));
        // L2: a reply over the per-attempt limit is refused and counts at most the limit, so the totals never pass the maximum.
        const std::size_t counted = dispatch.status == DispatchStatus::Ok ? std::min(dispatch.reply.size(), options.replyLimit) : 0;
        actual["reply_bytes"] = Json(static_cast<std::int64_t>(counted));
        if (dispatch.status == DispatchStatus::Ok && dispatch.reply.size() > options.replyLimit) actual["reply_over_limit"] = Json(true);
        att["actual"] = actual;
        actRep += counted;
        if (dispatch.status == DispatchStatus::Failed && !dispatch.failureCode.empty()) att["code"] = Json(dispatch.failureCode);  // MG-4374
        const auto recordOutcome = [&]() {
            Json e = Json::object();
            e["run"] = Json(run);
            e["attempt"] = Json(attempt);
            e["status"] = att["status"];
            if (att.contains("code")) e["code"] = att["code"];
            if (dispatch.status == DispatchStatus::Ok) {
                e["reply_sha256"] = Json(sha256Hex(dispatch.reply));
                e["reply_bytes"] = actual["reply_bytes"];
            }
            if (dispatch.status == DispatchStatus::Cancelled && dispatch.requestLeft) e["request_left"] = Json(true);  // MG-4784
            e["progress"] = att.contains("progress") ? att["progress"] : Json(false);
            e["verdict"] = att.contains("verdict") ? att["verdict"] : Json("");
            Json codes = Json::array();
            if (att.contains("refusals"))
                for (const auto& x : att["refusals"].asArray()) codes.push(x["code"]);
            e["refusal_codes"] = codes;
            e["codes"] = att.contains("codes") ? att["codes"] : Json::array();
            e["candidate"] = att.contains("candidate") ? att["candidate"] : Json("");
            if (auto st = appendRunEvent(service, branchId, kRepairOutcomeEvent, e); !st.ok()) {  // L3: the run stops as failed
                Json x = Json::object();
                x["code"] = Json(st.error().code);
                x["message"] = Json("the attempt's outcome could not be recorded, so the run stops: " + st.error().message);
                rec["refusals"].push(x);
                outcomeWriteFailed = true;
            }
            rec["attempts"].push(att);
        };
        if (dispatch.status != DispatchStatus::Ok) {
            recordOutcome();
            outcome = dispatch.status == DispatchStatus::Uncertain ? "uncertain" : dispatch.status == DispatchStatus::Cancelled ? "cancelled" : sentOut ? "failed" : "declined";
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
            recordOutcome();
        };
        if (chart::py::strip(dispatch.reply).empty() || dispatch.reply.size() > options.replyLimit) {
            refuseAttempt("chart.repair.reply", dispatch.reply.size() > options.replyLimit ? "the reply is over the size limit" : "the reply is empty");
            outcome = revisionTurn ? "refused" : "no_progress";
            break;
        }
        const std::string fragment = stripFence(dispatch.reply);
        // The reply's blocks, each a named (sent) block, each at most once; anything else is a rewrite (revision) or an
        // unusable reply (repair: exactly one block).
        std::vector<std::pair<BlockRef, std::string>> replyBlocks;
        if (revisionTurn) {
            std::string why;
            const auto spans = blocksOf(fragment, *dialect);
            for (const auto& line : chart::py::splitlines(fragment)) {
                const std::string t = chart::py::strip(line);
                if (t == "END OF SONG" || t == "SONG" || t.rfind("SONG ", 0) == 0) why = "the reply holds " + std::string(t == "END OF SONG" ? "END OF SONG" : "a SONG line");
            }
            if (spans.empty()) why = "the reply holds no block";
            if (why.empty() && !spans.empty()) {  // L1: nothing but blank and comment lines outside the blocks (no header line)
                int lineNo = 0;
                for (const auto& line : chart::py::splitlines(fragment)) {
                    ++lineNo;
                    const bool inside = std::any_of(spans.begin(), spans.end(), [&](const BlockSpan& b) { return lineNo >= b.firstLine && lineNo <= b.lastLine; });
                    const std::string t = chart::py::strip(line);
                    if (!inside && !t.empty() && t[0] != '#') {
                        why = "the reply holds line " + std::to_string(lineNo) + " (" + t.substr(0, 40) + ") outside its blocks";
                        break;
                    }
                }
            }
            for (const auto& sp : spans) {
                if (!why.empty()) break;
                if (std::find(sent.begin(), sent.end(), sp.ref) == sent.end()) why = "the reply holds block " + sp.ref.kind + " " + sp.ref.name + ", which was not named";
                for (const auto& [r, t] : replyBlocks)
                    if (r == sp.ref) why = "the reply holds block " + sp.ref.kind + " " + sp.ref.name + " twice";
                replyBlocks.emplace_back(sp.ref, blockText(fragment, sp));
            }
            if (!why.empty()) {
                refuseAttempt("chart.repair.rewrite", why + "; a whole rewrite is a separate take the person asks for");
                outcome = "refused";
                break;
            }
        } else {
            auto one = singleBlock(fragment, *dialect, nullptr);
            if (!one.ok() || std::find(sent.begin(), sent.end(), one.value().ref) == sent.end()) {
                refuseAttempt("chart.repair.reply", one.ok() ? "the reply's block " + one.value().ref.kind + " " + one.value().ref.name + " was not sent"
                                                             : one.error().message);
                outcome = "no_progress";
                break;
            }
            replyBlocks.emplace_back(one.value().ref, fragment);
        }
        // MG-4619 FR-008: with no stop reason reported, a reply block shorter than the block sent may be cut off: never applied.
        if (!dispatch.stopReported) {
            std::string shorter;
            for (const auto& [ref, blockNew] : replyBlocks) {
                auto ob = findBlock(working, *dialect, ref);
                if (ob.ok() && writtenLength(blockNew) < writtenLength(blockText(working, ob.value()))) shorter = ref.kind + " " + ref.name;
            }
            if (!shorter.empty()) {
                // MG-4619 T4 waits for the owner's yes: until then the message names only the refused block.
                refuseAttempt("chart.repair.reply_cut_off", shorter);
                outcome = revisionTurn ? "refused" : "no_progress";
                break;
            }
        }
        Json blocksJ = Json::array();
        for (const auto& [r, t] : replyBlocks) blocksJ.push(Json(r.kind + " " + r.name));
        if (revisionTurn) att["blocks"] = blocksJ;
        else att["block"] = blocksJ.asArray().front();
        std::string trial = working;
        std::vector<detail::Replaced> trialReplaced = replaced;
        std::string spliceError;
        for (const auto& [ref, blockNew] : replyBlocks) {
            auto ob = findBlock(trial, *dialect, ref);
            if (!ob.ok()) {
                spliceError = ob.error().code + ": " + ob.error().message;
                break;
            }
            trial = spliceBlock(trial, ob.value(), blockNew);
            if (std::none_of(trialReplaced.begin(), trialReplaced.end(), [&](const detail::Replaced& r) { return r.ref == ref; })) {
                auto hb = findBlock(text, *dialect, ref);
                if (!hb.ok()) {
                    spliceError = hb.error().code + ": " + hb.error().message;
                    break;
                }
                trialReplaced.push_back({ref, sha256Hex(blockText(text, hb.value())), {}});
            }
        }
        if (!spliceError.empty()) {
            refuseAttempt(spliceError.substr(0, spliceError.find(':')), spliceError);
            outcome = revisionTurn ? "refused" : "no_progress";
            break;
        }
        for (auto& r : trialReplaced) {
            auto nb = findBlock(trial, *dialect, r.ref);
            r.newSha = nb.ok() ? sha256Hex(blockText(trial, nb.value())) : std::string();
        }
        auto staged = detail::stageText(service, flow, snap, text, trial, trialReplaced, all, allFields, CandidateSource::AiVerb, "chart.repair",
                                        std::string(revisionTurn ? "chart revision" : "chart repair") + ", attempt " + std::to_string(attempt));
        att["verdict"] = Json(staged.result.verdict);
        Json rs = Json::array();
        bool onlyNewErrors = !staged.result.refusals.empty();
        for (const auto& e : staged.result.refusals) {
            Json x = Json::object();
            x["code"] = Json(e.code);
            x["message"] = Json(e.message);
            rs.push(x);
            if (e.code != "chart.patch.new_errors") onlyNewErrors = false;
        }
        att["refusals"] = rs;
        Json codes = Json::array();
        for (const auto& k : staged.resultKeys) codes.push(Json(k.substr(0, k.find('|'))));
        att["codes"] = codes;
        if (revisionTurn) {
            // FR-008/FR-009: a staged revision ends the run; a refusal for new F1 errors only gets one located repair turn
            // on the revised text; any other refusal ends the run.
            if (staged.result.verdict == "staged") {
                att["progress"] = Json(true);
                att["candidate"] = Json(staged.result.candidate);
                att["errors_after"] = Json(static_cast<int>(errorsOf(trial, *dialect).size()));
                recordOutcome();
                last = staged.result.candidate;
                errorsJ["end"] = att["errors_after"];
                outcome = "revised";
                break;
            }
            att["progress"] = Json(false);
            const auto trialErrors = errorsOf(trial, *dialect);
            att["errors_after"] = Json(static_cast<int>(trialErrors.size()));
            recordOutcome();
            if (!onlyNewErrors || trialErrors.empty()) {
                outcome = "refused";
                break;
            }
            if (outcomeWriteFailed) break;
            working = trial;
            replaced = trialReplaced;
            prevCount = trialErrors.size();
            revisionPending = false;
            continue;
        }
        // progress (attempt-local, in the working text's frame): the trial adds no error the working text did not have and
        // fixes at least one; never a count alone. stageText has already refused any error the head did not have.
        const BlockRef ref = replyBlocks.front().first;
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
            recordOutcome();
            outcome = "no_progress";
            break;
        }
        att["candidate"] = Json(staged.result.candidate);
        recordOutcome();
        if (outcomeWriteFailed) {
            if (!last.empty()) (void)flow.discard(last);
            last = staged.result.candidate;
            break;
        }
        if (!last.empty()) (void)flow.discard(last);
        last = staged.result.candidate;
        working = trial;
        replaced = trialReplaced;
        prevCount = keysT.size();
        errorsJ["end"] = Json(static_cast<int>(prevCount));
        if (revising) {  // the repair turn after a revision: staged means no error the base did not have
            outcome = "revised";
            break;
        }
        if (prevCount == 0) {
            outcome = "repaired";
            break;
        }
    }
    if (outcomeWriteFailed) outcome = "failed";
    rec["candidate"] = Json(last);  // "" when none is kept
    return finish(outcome);
}

}  // namespace mg::orch::chartpatch
