// Durable tool loop (MG-494). See include/midigenesis/workspace/durable_tool_loop.h and
// specs/494-mg-494-resume-retry-routing/data-model.md.
#include "midigenesis/workspace/durable_tool_loop.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::ws {

namespace {

constexpr const char* kStarted = "toolloop.started";
constexpr const char* kDispatched = "toolloop.turn_dispatched";
constexpr const char* kAnswered = "toolloop.turn_answered";
constexpr const char* kFailed = "toolloop.turn_failed";
constexpr const char* kToolStarted = "toolloop.tool_started";
constexpr const char* kToolResult = "toolloop.tool_result";
constexpr const char* kResolved = "toolloop.turn_resolved";
constexpr const char* kFinished = "toolloop.finished";

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

bool validLoopId(std::string_view id) {
    return !id.empty() && id.size() <= kMaxLoopIdBytes &&
           std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'; });
}

// ---------------- (de)serialisation of saved answers and tool results ----------------

Json usageJson(const ai::TokenUsage& u) {
    Json j = Json::object();
    j["reported"] = u.reported;
    j["input"] = u.inputTokens;
    j["output"] = u.outputTokens;
    j["cache_creation"] = u.cacheCreationInputTokens;
    j["cache_read"] = u.cacheReadInputTokens;
    j["reasoning"] = u.reasoningTokens;
    return j;
}
ai::TokenUsage usageFrom(const Json& j) {
    ai::TokenUsage u;
    u.reported = j["reported"].asBool();
    u.inputTokens = j["input"].asInt();
    u.outputTokens = j["output"].asInt();
    u.cacheCreationInputTokens = j["cache_creation"].asInt();
    u.cacheReadInputTokens = j["cache_read"].asInt();
    u.reasoningTokens = j["reasoning"].asInt();
    return u;
}

ai::StopReason stopReasonFromName(const std::string& name) {
    using S = ai::StopReason;
    for (S s : {S::None, S::EndTurn, S::MaxTokens, S::StopSequence, S::ToolUse, S::PauseTurn, S::Refusal, S::ContextWindowExceeded, S::Unknown})
        if (ai::stopReasonName(s) == name) return s;
    return S::Unknown;
}
ai::FailureKind failureKindFromName(const std::string& name) {
    using K = ai::FailureKind;
    for (K k : {K::None, K::Offline, K::PolicyRefused, K::ConsentRequired, K::CredentialMissing, K::InvalidRequest, K::Authentication,
                K::Permission, K::NotFound, K::RateLimited, K::SpendLimit, K::Overloaded, K::ServerError, K::Timeout, K::Cancelled,
                K::Network, K::MalformedResponse, K::Refusal, K::Unsupported, K::RemoteFallbackRefused, K::LimitExceeded, K::ContextExhausted})
        if (ai::failureKindName(k) == name) return k;
    return K::MalformedResponse;
}

std::string answerBytes(const ai::StructuredResponse& r) {
    Json j = Json::object();
    j["schema"] = kLoopAnswerSchema;
    j["text"] = r.text;
    Json calls = Json::array();
    for (const auto& c : r.toolCalls) {
        Json cj = Json::object();
        cj["id"] = c.id;
        cj["name"] = c.name;
        cj["input"] = c.input;
        calls.push(cj);
    }
    j["tool_calls"] = calls;
    j["stop_reason"] = ai::stopReasonName(r.stopReason);
    j["stop_reason_raw"] = r.stopReasonRaw;
    j["model"] = r.model;
    j["usage"] = usageJson(r.usage);
    return j.dump();
}

std::optional<ai::StructuredResponse> answerFrom(const std::string& bytes) {
    auto j = Json::parse(bytes);
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kLoopAnswerSchema) return std::nullopt;
    const Json& a = j.value();
    ai::StructuredResponse r;
    r.ok = true;
    r.text = a["text"].asString();
    if (!a["tool_calls"].isArray()) return std::nullopt;
    for (const auto& c : a["tool_calls"].asArray()) r.toolCalls.push_back(ai::ToolCall{c["id"].asString(), c["name"].asString(), c["input"]});
    r.stopReason = stopReasonFromName(a["stop_reason"].asString());
    r.stopReasonRaw = a["stop_reason_raw"].asString();
    r.model = a["model"].asString();
    r.usage = usageFrom(a["usage"]);
    return r;
}

std::string resultBytes(const ai::ToolOutcome& o) {
    Json j = Json::object();
    j["schema"] = kLoopResultSchema;
    j["content"] = o.content;
    j["is_error"] = !o.ok;
    return j.dump();
}
std::optional<ai::ToolOutcome> resultFrom(const std::string& bytes) {
    auto j = Json::parse(bytes);
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kLoopResultSchema) return std::nullopt;
    return ai::ToolOutcome{!j.value()["is_error"].asBool(), j.value()["content"].asString()};
}

// ---------------- the loop's durable log ----------------

enum class SendOutcome { None, Answered, FailedSent, FailedUnsent };

struct SendRecord {
    SendOutcome outcome = SendOutcome::None;
    std::string answerHash;  // Answered
    std::optional<ai::AnsweredBy> by;  // MG-4765
    std::string code, kind;  // Failed*
    int httpStatus = 0;
};
bool refusedByIt(const SendRecord& s) {
    return s.outcome == SendOutcome::FailedSent && ai::refusedByProvider(ai::makeFailure(failureKindFromName(s.kind), s.code, {}, s.httpStatus));
}
// MG-4765: it left, no answer came, and the provider did not refuse it: it may have been charged.
bool endedWithoutAnswer(const SendRecord& s) {
    if (s.outcome != SendOutcome::FailedSent || refusedByIt(s)) return false;
    const auto f = ai::makeFailure(failureKindFromName(s.kind), s.code, {}, s.httpStatus);
    return f.kind == ai::FailureKind::Cancelled || ai::noAnswerFromModel(f);
}
struct TurnLog {
    std::vector<SendRecord> sends;
    int retriesGranted = 0;
    bool abandoned = false;
    bool answered() const { return std::any_of(sends.begin(), sends.end(), [](const SendRecord& s) { return s.outcome == SendOutcome::Answered; }); }
    int unknownSends() const {
        return static_cast<int>(std::count_if(sends.begin(), sends.end(), [](const SendRecord& s) { return s.outcome == SendOutcome::None; }));
    }
    // Sends that reached the provider or whose outcome is unknown (refusals that provably sent nothing excluded).
    int delivered() const {
        return static_cast<int>(std::count_if(sends.begin(), sends.end(), [](const SendRecord& s) { return s.outcome != SendOutcome::FailedUnsent; }));
    }
    // MG-4765: delivered sends that the provider did not refuse itself.
    int counted() const {
        return delivered() - static_cast<int>(std::count_if(sends.begin(), sends.end(), [](const SendRecord& s) { return refusedByIt(s); }));
    }
    int lostSends() const { return unknownSends() + static_cast<int>(std::count_if(sends.begin(), sends.end(), endedWithoutAnswer)); }
    bool pending() const { return !answered() && !abandoned && lostSends() > retriesGranted; }
    // A dispatch without an answer that no person has resolved yet.
    bool unknownPending() const { return pending() && sends.back().outcome == SendOutcome::None; }
    bool failedPending() const { return pending() && endedWithoutAnswer(sends.back()); }
};
struct ToolLog {
    int starts = 0;
    std::optional<std::string> resultHash;
};
struct LoopLog {
    bool started = false;
    std::string digest;
    int maxIterations = 8;
    std::map<int, TurnLog> turns;
    std::map<std::pair<int, std::string>, ToolLog> tools;
    std::optional<bool> finishedOk;
    std::string finishCode;
    int records = 0;
    int startedAt = 0;
    int lastSend = 0;
    bool withTools = false;
    int maxTokens = 0;
};

Result<LoopLog> readLog(StoreReader& rd, const TaskId& task, std::string_view loopId) {
    auto evs = rd.eventsFor(task.str());
    if (!evs.ok()) return evs.error();
    if (auto s = rd.whole(); !s.ok()) return s.error();  // MG-5313: a turn that was sent may stand in the part that wasn't read
    LoopLog log;
    auto corrupt = [](const std::string& why) { return fail<LoopLog>("ws.toolloop.integrity", "tool-loop record: " + why); };
    int place = 0;
    for (const auto& e : evs.value()) {
        ++place;
        if (e.kind.rfind("toolloop.", 0) != 0) continue;
        auto pj = Json::parse(e.payload);
        if (!pj.ok() || !pj.value().isObject()) return corrupt("unreadable payload");
        const Json& p = pj.value();
        if (p["loop"].asString() != loopId) continue;
        ++log.records;
        if (e.kind == kStarted) {
            if (log.started) return corrupt("started twice");
            log.started = true;
            log.startedAt = place;
            log.digest = p["request_digest"].asString();
            log.maxIterations = static_cast<int>(p["max_iterations"].asInt(8));
            log.withTools = p["tools"].isArray() && !p["tools"].asArray().empty();
            log.maxTokens = static_cast<int>(p["max_tokens"].asInt(0));
            continue;
        }
        if (!log.started) return corrupt("record before start");
        const int turn = static_cast<int>(p["turn"].asInt(0));
        if (e.kind == kFinished) {
            log.finishedOk = p["ok"].asBool();
            log.finishCode = p["code"].asString();
            continue;
        }
        if (turn < 1 || turn > 32) return corrupt("turn out of range");
        TurnLog& t = log.turns[turn];
        if (e.kind == kDispatched || e.kind == kResolved) {  // MG-4765: the loop goes on after its end
            log.finishedOk.reset();
            log.finishCode.clear();
        }
        if (e.kind == kDispatched) {
            t.sends.push_back(SendRecord{});
            log.lastSend = place;
        } else if (e.kind == kAnswered || e.kind == kFailed) {
            if (t.sends.empty() || t.sends.back().outcome != SendOutcome::None) return corrupt("answer without dispatch");
            SendRecord& s = t.sends.back();
            if (e.kind == kAnswered) {
                s.outcome = SendOutcome::Answered;
                s.answerHash = p["answer"].asString();
                if (p["model"].isString()) s.by = ai::AnsweredBy{p["model"].asString(), p["provider"].asString()};
            } else {
                s.outcome = p["unsent"].asBool() ? SendOutcome::FailedUnsent : SendOutcome::FailedSent;
                s.code = p["code"].asString();
                s.kind = p["kind"].asString();
                s.httpStatus = static_cast<int>(p["http_status"].asInt(0));
            }
        } else if (e.kind == kResolved) {
            if (p["choice"].asString() == "retry") ++t.retriesGranted;
            else t.abandoned = true;
        } else if (e.kind == kToolStarted || e.kind == kToolResult) {
            ToolLog& tl = log.tools[{turn, p["tool_use_id"].asString()}];
            if (e.kind == kToolStarted) ++tl.starts;
            else tl.resultHash = p["result"].asString();
        } else {
            return corrupt("unknown kind");
        }
    }
    return log;
}

LoopInfo infoOf(const TaskId& task, std::string loop, const LoopLog& log) {
    LoopInfo i;
    i.task = task;
    i.loop = std::move(loop);
    i.requestDigest = log.digest;
    i.maxIterations = log.maxIterations;
    i.started = log.startedAt;
    i.lastSend = log.lastSend;
    i.withTools = log.withTools;
    i.maxTokens = log.maxTokens;
    for (const auto& [n, t] : log.turns) {
        if (t.answered()) ++i.turnsAnswered;
        i.sends += static_cast<int>(t.sends.size());
        i.deliveredSends += t.delivered();
        i.countedSends += t.counted();
        if (!t.answered()) i.unansweredSends += std::max(0, t.counted() - t.retriesGranted);
        if (t.unknownPending() && !i.unknownTurn) i.unknownTurn = n;
        if (t.failedPending() && !i.failedTurn) i.failedTurn = n;
        i.retryAgreed = i.retryAgreed || (!t.answered() && !t.abandoned && t.retriesGranted > 0 && !t.pending());
    }
    for (const auto& [k, tl] : log.tools)
        if (tl.resultHash) ++i.toolResults;
    const bool abandoned = std::any_of(log.turns.begin(), log.turns.end(), [](const auto& t) { return t.second.abandoned && !t.second.answered(); });
    if (!log.started) i.status = LoopStatus::NotStarted;
    else if (!log.finishedOk && abandoned) {
        i.status = LoopStatus::FinishedFailed;  // the person abandoned it; nothing more is ever sent
        i.finishCode = "toolloop.abandoned";
    } else if (log.finishedOk) {
        i.status = *log.finishedOk ? LoopStatus::FinishedOk : LoopStatus::FinishedFailed;
        i.finishCode = log.finishCode;
    } else if (i.unknownTurn) i.status = LoopStatus::DecisionNeeded;
    else i.status = LoopStatus::InProgress;
    return i;
}

std::string lostResultText() {
    return "Error: the result of this tool call was lost in an interruption and the tool was not run again because it can "
           "change the project. Check the staged proposals before calling it again.";
}

// The journal hooks: every record is one store transaction committed before the loop proceeds.
class Journal final : public ai::ToolLoopJournal {
public:
    Journal(WorkspaceStore& store, IdGenerator& ids, TaskId task, std::string loop, LoopLog log, const DurableLoopOptions& o,
            const std::vector<ai::ClientTool>& tools)
        : store_(store), ids_(ids), task_(std::move(task)), loop_(std::move(loop)), log_(std::move(log)), opts_(o) {
        for (const auto& t : tools) handlers_[t.definition.name] = &t.handler;
        for (const auto& [n, t] : log_.turns) priorSends += t.delivered();
    }

    std::optional<Error> error;  // integrity problems: the run returns this error
    int lost = 0;
    bool resent = false;
    bool sent = false;  // a request left in this run
    bool replyNotRecorded = false;
    int recomputed = 0, mismatches = 0;
    int priorSends = 0;

    Status record(const char* kind, Json payload, const std::optional<std::string>& blob = std::nullopt, std::string* blobHash = nullptr) {
        if (opts_.recordLimit && written_ >= *opts_.recordLimit)
            return Status::fail("toolloop.interrupted", "interrupted (test seam): no further record is written");
        auto id = ids_.next<IdKind::Event>();
        if (!id.ok()) return id.error();
        auto tx = store_.write();
        if (!tx.ok()) return tx.error();
        auto& w = *tx.value();
        if (blob) {
            auto put = w.writeBlobs().put(BlobKind::Response, *blob);
            if (!put.ok()) return put.error();
            if (blobHash) *blobHash = put.value().ref.hash;
        }
        payload["loop"] = loop_;
        if (blobHash) payload[std::string(kind) == kAnswered ? "answer" : "result"] = *blobHash;
        if (auto s = w.appendEvent(EventRecord{id.value(), kind, task_.str(), payload.dump(), utcNow()}); !s.ok()) return s;
        if (auto s = w.commit(); !s.ok()) return s;
        ++written_;
        return okStatus();
    }

    // MG-4708: whether the store already holds turn `iteration`'s answered record for its last send: its answer hash,
    // "" when it surely does not, or an error when the store could not be read (then nothing is written again, so a turn
    // never gets two answered records).
    Result<std::string> answeredOnRecord(int iteration) {
        auto rd = store_.read();
        if (!rd.ok()) return rd.error();
        auto log = readLog(*rd.value(), task_, loop_);
        if (!log.ok()) return log.error();
        const auto it = log.value().turns.find(iteration);
        const auto mine = log_.turns.find(iteration);
        if (it == log.value().turns.end() || mine == log_.turns.end() || it->second.sends.size() != mine->second.sends.size())
            return std::string();
        const SendRecord& last = it->second.sends.back();
        if (last.outcome != SendOutcome::Answered || last.answerHash.empty()) return std::string();
        return last.answerHash;
    }

    std::optional<ai::ProviderFailure> recordFailure(const Status& s) {
        const bool seam = s.error().code == "toolloop.interrupted";
        return ai::makeFailure(ai::FailureKind::PolicyRefused, seam ? "toolloop.interrupted" : "toolloop.record",
                               seam ? s.error().message
                                    : "the tool loop could not be recorded in the workspace (" + s.error().code + "); nothing further was sent or run");
    }

    Status start(const std::string& digest, const std::vector<ai::ClientTool>& tools, int maxIterations, int maxTokens) {
        Json p = Json::object();
        p["request_digest"] = digest;
        p["max_iterations"] = maxIterations;
        p["max_tokens"] = maxTokens;
        Json names = Json::array();
        for (const auto& t : tools) names.push(t.definition.name);
        p["tools"] = names;
        return record(kStarted, p);
    }

    // Not for a loop that ended without a result: it is replayed as it ended.
    bool holdsAnswer(int iteration) const override {
        const auto t = log_.turns.find(iteration);
        return log_.finishedOk.value_or(true) && t != log_.turns.end() && t->second.answered();
    }

    std::optional<ai::StructuredResponse> savedResponse(int iteration) override {
        auto it = log_.turns.find(iteration);
        if (it == log_.turns.end()) return std::nullopt;
        for (const auto& s : it->second.sends) {
            if (s.outcome == SendOutcome::Answered) {
                auto bytes = store_.read();
                if (!bytes.ok()) return integrity(bytes.error().code);
                auto b = bytes.value()->blobs().get(s.answerHash, BlobKind::Response);
                if (!b.ok()) return integrity(b.error().code);
                auto r = answerFrom(b.value());
                if (!r) return integrity("unreadable saved answer");
                r->isMock = false;
                r->answeredBy = s.by ? s.by : opts_.unnamedAnswersBy;
                return r;
            }
        }
        const auto& last = it->second.sends.empty() ? SendRecord{} : it->second.sends.back();
        if (!it->second.sends.empty() && last.outcome == SendOutcome::FailedSent && !maySendAgain(last) &&
            !(endedWithoutAnswer(last) && !it->second.pending())) {  // MG-4765: unless the person decided about it
            ai::StructuredResponse r;
            r.ok = false;
            r.failure = ai::makeFailure(failureKindFromName(last.kind), last.code, "saved failure of this turn (it was sent; not repeated)",
                                        last.httpStatus);
            return r;
        }
        return std::nullopt;
    }

    std::optional<ai::ProviderFailure> beforeSend(int iteration, const ai::StructuredRequest& req) override {
        TurnLog& t = log_.turns[iteration];
        if (t.abandoned) return ai::makeFailure(ai::FailureKind::Cancelled, "toolloop.abandoned", "the person abandoned this loop; nothing was sent");
        if (t.unknownPending())
            return ai::makeFailure(ai::FailureKind::PolicyRefused, "toolloop.decision_needed",
                                   "turn " + std::to_string(iteration) +
                                       " was sent but its answer was not saved; it may already have been charged. Nothing is sent until the person decides.");
        if (opts_.beforeNewSend && !asked_) {
            if (auto no = opts_.beforeNewSend()) return no;
            asked_ = true;
        }
        if (opts_.maxSends) {  // MG-611 follow-up: earlier runs' sends count against the loop's budget
            int total = 0;
            for (const auto& [n, tl] : log_.turns)
                total += tl.delivered() - static_cast<int>(std::count_if(tl.sends.begin(), tl.sends.end(), [this](const SendRecord& s) { return maySendAgain(s); }));
            if (total >= *opts_.maxSends)
                return ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.calls",
                                       "the loop's provider call budget is spent (" + std::to_string(total) + " recorded send(s)); nothing was sent");
        }
        const bool resend = t.lostSends() > 0;
        Json p = Json::object();
        p["turn"] = iteration;
        p["send"] = static_cast<std::int64_t>(t.sends.size() + 1);
        if (resend) p["resent_after_unknown"] = true;
        if (req.tools.empty() && !handlers_.empty()) p["without_tools"] = true;  // MG-4554 (absent when the tools were offered)
        if (auto s = record(kDispatched, p); !s.ok()) return recordFailure(s);
        t.sends.push_back(SendRecord{});
        sent = true;
        if (resend) resent = true;
        return std::nullopt;
    }

    std::optional<ai::ProviderFailure> afterResponse(int iteration, const ai::StructuredResponse& r) override {
        TurnLog& t = log_.turns[iteration];
        if (opts_.openWithoutAnswer && !r.ok && (ai::noAnswerFromModel(r.failure) || r.failure.kind == ai::FailureKind::Cancelled) && !ai::failedBeforeSending(r.failure) && !ai::refusedByProvider(r.failure))
            return std::nullopt;  // MG-4765: nobody knows whether it was charged; the turn stays without an answer
        Json p = Json::object();
        p["turn"] = iteration;
        if (opts_.ledgerAttempt)
            if (auto a = opts_.ledgerAttempt()) p["ledger_attempt"] = a->str();
        Status s = okStatus();
        SendRecord rec;
        if (r.ok) {
            p["stop_reason"] = ai::stopReasonName(r.stopReason);
            p["usage_known"] = r.usage.reported;
            if (opts_.asked) {
                p["model"] = opts_.asked->model;
                p["provider"] = opts_.asked->provider;
            }
            if (t.sends.size() > 1) p["new_answer"] = true;  // nondeterminism: may differ from a lost earlier answer
            std::string hash;
            const std::string bytes = answerBytes(r);
            s = record(kAnswered, p, bytes, &hash);
            // MG-4708: the answer is paid for. When its record fails, read whether the first write is there after all (so the
            // turn never has two answered records), and write it once more if not. Nothing is resent either way. The test
            // seam (a crash at this point) is not retried.
            if (!s.ok() && s.error().code != "toolloop.interrupted") {
                auto there = answeredOnRecord(iteration);
                if (!there.ok()) {
                    // the read failed: the first write may be stored, so nothing is written again (judge, research)
                } else if (!there.value().empty()) {
                    s = okStatus();
                    hash = there.value();
                } else {
                    s = record(kAnswered, p, bytes, &hash);
                }
            }
            rec.outcome = SendOutcome::Answered;
            rec.answerHash = hash;
        } else {
            const bool unsent = ai::failedBeforeSending(r.failure);
            p["code"] = r.failure.code.substr(0, 64);
            p["kind"] = ai::failureKindName(r.failure.kind);
            p["http_status"] = r.failure.httpStatus;
            p["unsent"] = unsent;
            s = record(kFailed, p);
            rec.outcome = unsent ? SendOutcome::FailedUnsent : SendOutcome::FailedSent;
            rec.code = r.failure.code;
            rec.kind = ai::failureKindName(r.failure.kind);
            rec.httpStatus = r.failure.httpStatus;
        }
        if (!s.ok()) {
            replyNotRecorded = rec.outcome != SendOutcome::FailedUnsent;
            return recordFailure(s);
        }
        if (!t.sends.empty()) t.sends.back() = rec;
        return std::nullopt;
    }

    std::optional<ai::ToolOutcome> savedToolResult(int iteration, const ai::ToolCall& call) override {
        auto it = log_.tools.find({iteration, call.id});
        if (it == log_.tools.end()) return std::nullopt;
        if (it->second.resultHash) {
            auto rd = store_.read();
            if (!rd.ok()) return integrityTool(rd.error().code);
            auto b = rd.value()->blobs().get(*it->second.resultHash, BlobKind::Response);
            if (!b.ok()) return integrityTool(b.error().code);
            auto o = resultFrom(b.value());
            if (!o) return integrityTool("unreadable saved tool result");
            if (opts_.recompute && opts_.recompute(call.name)) {  // MG-611 follow-up: rebuild the in-memory effect
                if (auto h = handlers_.find(call.name); h != handlers_.end() && h->second && *h->second) {
                    const ai::ToolOutcome again = (*h->second)(call.input);
                    ++recomputed;
                    if (again.ok != o->ok || again.content != o->content) ++mismatches;  // the saved result is kept
                }
            }
            return o;
        }
        if (it->second.starts == 0) return std::nullopt;
        if (opts_.rerunSafe && opts_.rerunSafe(call.name)) return std::nullopt;  // read/analyze: run again
        // A state-changing tool that was started without a saved result is never run twice.
        ai::ToolOutcome lostOutcome{false, lostResultText()};
        Json p = Json::object();
        p["turn"] = iteration;
        p["tool_use_id"] = call.id;
        p["tool"] = call.name;
        p["is_error"] = true;
        p["origin"] = "lost";
        std::string hash;
        if (auto s = record(kToolResult, p, resultBytes(lostOutcome), &hash); !s.ok()) {
            pendingFailure_ = recordFailure(s);
            return std::nullopt;  // beforeTool reports the failure; nothing is run
        }
        it->second.resultHash = hash;
        ++lost;
        return lostOutcome;
    }

    std::optional<ai::ProviderFailure> beforeTool(int iteration, const ai::ToolCall& call) override {
        if (pendingFailure_) return std::exchange(pendingFailure_, std::nullopt);
        if (error) return ai::makeFailure(ai::FailureKind::PolicyRefused, error->code, error->message);
        Json p = Json::object();
        p["turn"] = iteration;
        p["tool_use_id"] = call.id;
        p["tool"] = call.name;
        if (auto s = record(kToolStarted, p); !s.ok()) return recordFailure(s);
        ++log_.tools[{iteration, call.id}].starts;
        return std::nullopt;
    }

    std::optional<ai::ProviderFailure> afterTool(int iteration, const ai::ToolCall& call, const ai::ToolOutcome& o) override {
        Json p = Json::object();
        p["turn"] = iteration;
        p["tool_use_id"] = call.id;
        p["tool"] = call.name;
        p["is_error"] = !o.ok;
        p["origin"] = "ran";
        std::string hash;
        if (auto s = record(kToolResult, p, resultBytes(o), &hash); !s.ok()) return recordFailure(s);
        log_.tools[{iteration, call.id}].resultHash = hash;
        return std::nullopt;
    }

    const LoopLog& log() const { return log_; }

private:
    // MG-4765: a refusal by the provider itself, in a resumed run and a loop that has no result.
    bool maySendAgain(const SendRecord& s) const {
        return opts_.openWithoutAnswer && !log_.finishedOk.value_or(false) && refusedByIt(s);
    }
    std::optional<ai::StructuredResponse> integrity(const std::string& why) {
        if (!error) error = Error{"ws.toolloop.integrity", "a saved tool-loop answer cannot be read (" + why + "); nothing was sent"};
        ai::StructuredResponse r;
        r.ok = false;
        r.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, "ws.toolloop.integrity", error->message);
        return r;
    }
    std::optional<ai::ToolOutcome> integrityTool(const std::string& why) {
        if (!error) error = Error{"ws.toolloop.integrity", "a saved tool result cannot be read (" + why + "); nothing was run"};
        return std::nullopt;  // beforeTool reports it
    }

    WorkspaceStore& store_;
    IdGenerator& ids_;
    TaskId task_;
    std::string loop_;
    LoopLog log_;
    const DurableLoopOptions& opts_;
    int written_ = 0;
    bool asked_ = false;
    std::optional<ai::ProviderFailure> pendingFailure_;
    std::map<std::string, const ai::ToolHandler*> handlers_;
};

// Whether a loop result ends the loop for good (recorded as finished).
bool finalOutcome(const ai::ToolLoopResult& r, bool openWithoutAnswer) {
    if (r.ok) return true;
    const std::string& c = r.failure.code;
    if (c == "toolloop.decision_needed" || c == "toolloop.record" || c == "toolloop.interrupted" || c == "ws.toolloop.integrity") return false;
    if (c == "toolloop.abandoned") return true;
    if (c.rfind("tool.", 0) == 0) return true;  // MG-174 protocol and bound failures are final
    if (openWithoutAnswer && r.providerCalls > 0 && (ai::noAnswerFromModel(r.failure) || r.failure.kind == ai::FailureKind::Cancelled)) return false;  // MG-4765
    return !ai::failedBeforeSending(r.failure);  // nothing sent: the turn may be sent again later
}

}  // namespace

std::string_view loopStatusName(LoopStatus s) {
    switch (s) {
        case LoopStatus::NotStarted: return "not_started";
        case LoopStatus::InProgress: return "in_progress";
        case LoopStatus::DecisionNeeded: return "decision_needed";
        case LoopStatus::FinishedOk: return "finished_ok";
        case LoopStatus::FinishedFailed: return "finished_failed";
    }
    return "in_progress";
}

std::string loopRequestDigest(const ai::StructuredRequest& request, const std::vector<ai::ClientTool>& tools) {
    Json j = Json::object();
    j["model"] = request.model;
    j["system"] = request.system;
    j["max_tokens"] = request.maxTokens;
    if (request.outputSchema) j["output_schema"] = *request.outputSchema;
    Json turns = Json::array();
    for (const auto& t : request.turns) {
        Json tj = Json::object();
        tj["role"] = t.role;
        tj["text"] = t.text;
        Json calls = Json::array();
        for (const auto& c : t.toolCalls) {
            Json cj = Json::object();
            cj["id"] = c.id;
            cj["name"] = c.name;
            cj["input"] = c.input;
            calls.push(cj);
        }
        tj["tool_calls"] = calls;
        Json results = Json::array();
        for (const auto& r : t.toolResults) {
            Json rj = Json::object();
            rj["id"] = r.toolUseId;
            rj["content"] = r.content;
            rj["is_error"] = r.isError;
            results.push(rj);
        }
        tj["tool_results"] = results;
        turns.push(tj);
    }
    j["turns"] = turns;
    Json defs = Json::array();
    for (const auto& t : tools) {
        Json d = Json::object();
        d["name"] = t.definition.name;
        d["description"] = t.definition.description;
        d["input_schema"] = t.definition.inputSchema;
        d["strict"] = t.definition.strict;
        defs.push(d);
    }
    j["tools"] = defs;
    return sha256Hex(j.dump());
}

Result<DurableLoopRun> runDurableToolLoop(WorkspaceStore& store, const TaskId& task, const std::string& loopId, ai::ModelProvider& provider,
                                          const ai::StructuredRequest& request, const std::vector<ai::ClientTool>& tools,
                                          DurableLoopOptions options, IdGenerator& ids) {
    using R = Result<DurableLoopRun>;
    if (!validLoopId(loopId)) return fail<DurableLoopRun>("ws.toolloop.id", "a loop id is 1..48 of [a-z0-9_-]");
    LoopLog log;
    {
        auto rd = store.read();
        if (!rd.ok()) return rd.error();
        auto t = rd.value()->task(task);
        if (!t.ok()) return t.error();
        if (!t.value()) return fail<DurableLoopRun>("ws.toolloop.not_found", "no task " + task.str());
        auto l = readLog(*rd.value(), task, loopId);
        if (!l.ok()) return l.error();
        log = std::move(l).take();
    }
    if (store.readOnly()) return fail<DurableLoopRun>("ws.service.read_only", "workspace is open read-only; the loop is not run");
    const std::string digest = loopRequestDigest(request, tools);
    if (log.started && log.digest != digest && !options.anyRequest)
        return fail<DurableLoopRun>("ws.toolloop.changed",
                                    "loop '" + loopId + "' was started with another request or tool set; start a new loop instead");
    const bool wasStarted = log.started;
    const bool wasFinished = log.finishedOk.has_value();
    const int maxIterations = wasStarted ? log.maxIterations : std::clamp(options.loop.maxIterations, 1, 32);
    Journal journal(store, ids, task, loopId, std::move(log), options, tools);
    DurableLoopRun run;
    if (!wasStarted) {
        if (auto s = journal.start(digest, tools, maxIterations, request.maxTokens); !s.ok()) {
            run.result.failure = *journal.recordFailure(s);
            run.status = LoopStatus::NotStarted;
            return run;
        }
    }
    ai::ToolLoopOptions lo = options.loop;
    lo.maxIterations = maxIterations;
    lo.journal = &journal;
    if (lo.correlationId.empty()) lo.correlationId = loopId;
    ai::StructuredRequest asked = request;
    asked.recorded = true;  // MG-4749: the journal writes each send before it happens
    run.result = ai::runToolLoop(provider, asked, tools, lo);
    if (journal.error) return journal.error.value();
    run.providerCalls = run.result.providerCalls;
    run.replayedTurns = run.result.replayedTurns;
    run.replayedToolResults = run.result.replayedToolResults;
    run.lostToolResults = journal.lost;
    run.resentAfterUnknown = journal.resent;
    run.replyNotRecorded = journal.replyNotRecorded;
    run.recomputedToolResults = journal.recomputed;
    run.recomputeMismatches = journal.mismatches;
    run.priorSends = journal.priorSends;
    if (!options.anyRequest && (!wasFinished || journal.sent) && finalOutcome(run.result, options.openWithoutAnswer)) {
        Json p = Json::object();
        p["ok"] = run.result.ok;
        p["code"] = run.result.ok ? std::string() : run.result.failure.code.substr(0, 64);
        p["turns"] = run.result.iterations;
        if (auto s = journal.record(kFinished, p); !s.ok()) {
            run.result.ok = false;
            run.result.failure = *journal.recordFailure(s);
        }
    }
    auto info = loopStatus(store, task, loopId);
    if (!info.ok()) {
        // MG-4708: the answer that couldn't be recorded goes back to the run, not only an error. MG-5313: so does one that arrived while
        // the records can be read only in part.
        if (!run.replyNotRecorded && info.error().code != kPartReadCode) return info.error();
        run.status = LoopStatus::DecisionNeeded;
        return R(std::move(run));
    }
    run.status = info.value().status;
    return R(std::move(run));
}

Result<LoopInfo> loopStatus(WorkspaceStore& store, const TaskId& task, std::string_view loopId) {
    if (!validLoopId(loopId)) return fail<LoopInfo>("ws.toolloop.id", "a loop id is 1..48 of [a-z0-9_-]");
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto log = readLog(*rd.value(), task, loopId);
    if (!log.ok()) return log.error();
    return infoOf(task, std::string(loopId), log.value());
}

Result<std::vector<LoopInfo>> openLoops(WorkspaceStore& store) {
    using R = Result<std::vector<LoopInfo>>;
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto sessions = rd.value()->sessions();
    if (!sessions.ok()) return sessions.error();
    std::vector<LoopInfo> out;
    for (const auto& s : sessions.value()) {
        auto tasks = rd.value()->tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value()) {
            auto evs = rd.value()->eventsFor(t.id.str());
            if (!evs.ok()) return evs.error();
            std::vector<std::string> loops;
            for (const auto& e : evs.value()) {
                if (e.kind != kStarted) continue;
                auto p = Json::parse(e.payload);
                if (p.ok()) loops.push_back(p.value()["loop"].asString());
            }
            for (const auto& l : loops) {
                auto log = readLog(*rd.value(), t.id, l);
                if (!log.ok()) return log.error();
                LoopInfo i = infoOf(t.id, l, log.value());
                if (i.status == LoopStatus::InProgress || i.status == LoopStatus::DecisionNeeded) out.push_back(std::move(i));
            }
        }
    }
    if (auto s = rd.value()->whole(); !s.ok()) return s.error();  // MG-5313
    return R(std::move(out));
}

Result<std::vector<LoopInfo>> recordedLoops(WorkspaceStore& store, std::string_view prefix) {
    using R = Result<std::vector<LoopInfo>>;
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto sessions = rd.value()->sessions();
    if (!sessions.ok()) return sessions.error();
    std::vector<LoopInfo> out;
    for (const auto& s : sessions.value()) {
        auto tasks = rd.value()->tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value()) {
            auto evs = rd.value()->eventsFor(t.id.str());
            if (!evs.ok()) return evs.error();
            std::set<std::string> loops;
            for (const auto& e : evs.value()) {
                if (e.kind.rfind("toolloop.", 0) != 0) continue;
                auto p = Json::parse(e.payload);
                if (!p.ok() || !p.value().isObject()) return R::fail("ws.toolloop.integrity", "tool-loop record: unreadable payload");
                const std::string loop = p.value()["loop"].asString();
                if (!validLoopId(loop)) return R::fail("ws.toolloop.integrity", "tool-loop record: no loop id");
                if (loop.rfind(prefix, 0) == 0) loops.insert(loop);
            }
            for (const auto& l : loops) {
                auto log = readLog(*rd.value(), t.id, l);
                if (!log.ok()) return log.error();
                out.push_back(infoOf(t.id, l, log.value()));
            }
        }
    }
    if (auto s = rd.value()->whole(); !s.ok()) return s.error();  // MG-5313
    return R(std::move(out));
}

Status resolveUnknownTurn(WorkspaceStore& store, const TaskId& task, std::string_view loopId, Resolution choice, const Actor& actor,
                          bool acknowledgePossibleDuplicateCharge, bool billable, IdGenerator& ids) {
    return resolveUnknownTurns(store, std::vector<LoopDecision>{LoopDecision{task, std::string(loopId), choice, acknowledgePossibleDuplicateCharge}}, actor, billable, ids);
}

Status resolveUnknownTurns(WorkspaceStore& store, const std::vector<LoopDecision>& decisions, const Actor& actor, bool billable, IdGenerator& ids) {
    for (const auto& d : decisions)
        if (!validLoopId(d.loop)) return Status::fail("ws.toolloop.id", "a loop id is 1..48 of [a-z0-9_-]");
    if (actor.kind != ActorKind::User)
        return Status::fail("ws.toolloop.not_permitted", "only the person decides about a turn whose answer was lost");
    if (store.readOnly()) return Status::fail("ws.service.read_only", "workspace is open read-only");
    for (const auto& d : decisions) {
        if (d.choice == Resolution::Send) return Status::fail("ws.toolloop.choice", "a sent turn can be retried or abandoned, not sent as new");
        if (d.choice == Resolution::Retry && billable && !d.acknowledgePossibleDuplicateCharge)
            return Status::fail("ws.toolloop.confirmation",
                                "the lost turn may already have been charged; retrying may charge again - confirm to retry");
    }
    if (decisions.empty()) return okStatus();
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    for (const auto& d : decisions) {
        auto evt = ids.next<IdKind::Event>();
        if (!evt.ok()) return evt.error();
        auto log = readLog(w, d.task, d.loop);
        if (!log.ok()) return log.error();
        const LoopInfo info = infoOf(d.task, d.loop, log.value());
        const auto turn = info.status == LoopStatus::DecisionNeeded ? info.unknownTurn : info.failedTurn;
        if (!turn) return Status::fail("ws.toolloop.state", "loop '" + d.loop + "' has no turn waiting for a decision");
        Json p = Json::object();
        p["loop"] = d.loop;
        p["turn"] = *turn;
        p["choice"] = d.choice == Resolution::Retry ? "retry" : "abandon";
        p["actor"] = actor.label();
        p["acknowledged"] = d.acknowledgePossibleDuplicateCharge;
        p["billable"] = billable;
        if (auto s = w.appendEvent(EventRecord{evt.value(), kResolved, d.task.str(), p.dump(), utcNow()}); !s.ok()) return s;
    }
    return w.commit();
}

}  // namespace mg::ws
