// MG-1326: the job timing record builder and its check (job_timing.h; formats in the feature's data-model.md).
#include "job_timing.h"

#include "canonjson.h"

#include <algorithm>
#include <chrono>
#include <optional>
#include <set>
#include <utility>

namespace mgevidence {

namespace {

[[noreturn]] void malformed(const std::string& message) { throw JobTimingMalformed(message); }

bool validJobId(const mg::Json& v) {
    if (!v.isString()) return false;
    const std::string s = v.asString();
    if (s.empty() || s.size() > 128) return false;
    for (const char ch : s) {
        const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '.' ||
                        ch == '_' || ch == '-';
        if (!ok) return false;
    }
    return true;
}

bool hasExactKeys(const mg::Json& v, const std::set<std::string>& keys) {
    if (!v.isObject() || v.asObject().size() != keys.size()) return false;
    for (const auto& k : keys)
        if (!v.contains(k)) return false;
    return true;
}

std::vector<std::string> nonEmptyLines(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        std::string line(text.substr(start, end - start));
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back(std::move(line));
        start = end + 1;
    }
    return out;
}

const std::set<std::string> kRecordFields = {
    "schema",          "job",           "attempt",          "queue_entered_ms",       "started_ms",
    "write_started_ms", "ended_ms",     "ended",            "job_ms",                 "queue_ms",
    "provider_source", "provider_first_send_ms", "provider_last_answer_ms", "provider_span_ms", "provider_busy_ms",
    "provider_calls",  "provider_mock", "write_ms",         "other_ms"};

std::optional<std::int64_t> opt(const mg::Json& v) {
    if (v.isInt()) return v.asInt();
    return std::nullopt;
}

bool intOrNull(const mg::Json& v) { return v.isInt() || v.isNull(); }

}  // namespace

std::int64_t steadyNowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

JobTimer::JobTimer(std::function<std::int64_t()> nowMs) : now_(std::move(nowMs)) {}

void JobTimer::mark(const char* name) {
    mg::Json m = mg::Json::object();
    m["mark"] = name;
    m["t_ms"] = now_();
    lines_.push_back(dumps(m, Form::Compact));
}

void JobTimer::queued() { mark(kMarkQueueEntered); }
void JobTimer::started() { mark(kMarkStarted); }
void JobTimer::providerSend() { mark(kMarkProviderSend); }
void JobTimer::providerAnswer() { mark(kMarkProviderAnswer); }
void JobTimer::writeStarted() { mark(kMarkWriteStarted); }
void JobTimer::written() { mark(kMarkWritten); }
void JobTimer::cancelled() { mark(kMarkCancelled); }

void JobTimer::providerCall(std::int64_t durationMs) {
    mg::Json m = mg::Json::object();
    m["mark"] = kMarkProviderCall;
    m["duration_ms"] = durationMs;
    lines_.push_back(dumps(m, Form::Compact));
}

std::string JobTimer::marksText(const std::string& job, std::int64_t attempt, bool providerMock,
                                bool providerCalled) const {
    mg::Json h = mg::Json::object();
    h["job"] = job;
    h["attempt"] = attempt;
    h["provider_mock"] = providerMock;
    h["provider_called"] = providerCalled;
    std::string text = dumps(h, Form::Compact) + "\n";
    for (const auto& l : lines_) text += l + "\n";
    return text;
}

mg::Json JobTimer::record(const std::string& job, std::int64_t attempt, bool providerMock, bool providerCalled) const {
    return buildRecord(marksText(job, attempt, providerMock, providerCalled));
}

mg::Json buildRecord(std::string_view marksFileText) {
    const std::vector<std::string> lines = nonEmptyLines(marksFileText);
    if (lines.empty()) malformed("the marks file is empty");
    std::string perr;
    const auto header = parseJson(lines[0], &perr);
    if (!header || !hasExactKeys(*header, {"job", "attempt", "provider_mock", "provider_called"}))
        malformed("line 1 is not the header {job, attempt, provider_mock, provider_called}");
    const mg::Json& h = *header;
    if (!validJobId(h["job"])) malformed("the job id must be 1..128 characters of A-Z a-z 0-9 . _ -");
    if (!h["attempt"].isInt() || h["attempt"].asInt() < 1) malformed("the attempt must be an integer >= 1");
    if (!h["provider_mock"].isBool() || !h["provider_called"].isBool())
        malformed("provider_mock and provider_called must be true or false");
    const bool called = h["provider_called"].asBool();

    std::optional<std::int64_t> queueEntered, started, writeStarted, written, cancelled;
    std::vector<std::int64_t> sends, answers, durations;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const std::string where = "line " + std::to_string(i + 1);
        const auto m = parseJson(lines[i], &perr);
        if (!m || !m->isObject() || !(*m)["mark"].isString()) malformed(where + " is not a mark object");
        const std::string name = (*m)["mark"].asString();
        if (name == kMarkProviderCall) {
            if (!hasExactKeys(*m, {"mark", "duration_ms"}) || !(*m)["duration_ms"].isInt() ||
                (*m)["duration_ms"].asInt() < 0)
                malformed(where + ": provider_call needs only duration_ms, an integer >= 0");
            durations.push_back((*m)["duration_ms"].asInt());
            continue;
        }
        if (!hasExactKeys(*m, {"mark", "t_ms"}) || !(*m)["t_ms"].isInt())
            malformed(where + ": a mark needs only t_ms, an integer");
        const std::int64_t t = (*m)["t_ms"].asInt();
        auto once = [&](std::optional<std::int64_t>& slot) {
            if (slot) malformed(where + ": the mark " + name + " appears twice");
            slot = t;
        };
        if (name == kMarkQueueEntered) once(queueEntered);
        else if (name == kMarkStarted) once(started);
        else if (name == kMarkWriteStarted) once(writeStarted);
        else if (name == kMarkWritten) once(written);
        else if (name == kMarkCancelled) once(cancelled);
        else if (name == kMarkProviderSend) sends.push_back(t);
        else if (name == kMarkProviderAnswer) answers.push_back(t);
        else malformed(where + ": unknown mark " + name);
    }
    if (!queueEntered || !started) malformed("queue_entered and started are both required");
    if (written.has_value() == cancelled.has_value()) malformed("exactly one of written or cancelled is required");
    if (written.has_value() != writeStarted.has_value()) malformed("write_started goes with written, and only with it");
    const bool open = cancelled && sends.size() == answers.size() + 1;  // cancelled while its last call was not answered
    if (sends.size() != answers.size() && !open)
        malformed("provider_send and provider_answer must come in pairs; only a cancelled job may have one send without an answer");
    if (!sends.empty() && !durations.empty()) malformed("send/answer pairs and provider_call lines are never mixed");
    if (!called && (!sends.empty() || !durations.empty()))
        malformed("provider_called is false but the file has provider lines");

    for (std::size_t k = 0; k < answers.size(); ++k)
        if (answers[k] < sends[k])
            throw JobTimingRefused("not_monotonic", "provider call " + std::to_string(k + 1) + " has its answer (" +
                                                        std::to_string(answers[k]) + " ms) before its send (" + std::to_string(sends[k]) + " ms)");
    if (open && sends.back() > *cancelled)
        throw JobTimingRefused("provider_outside_job", "provider call " + std::to_string(sends.size()) + " was sent (" +
                                                           std::to_string(sends.back()) + " ms) after the job was cancelled (" +
                                                           std::to_string(*cancelled) + " ms)");

    const std::int64_t ended = written ? *written : *cancelled;
    mg::Json r = mg::Json::object();
    r["schema"] = kJobTimingSchema;
    r["job"] = h["job"];
    r["attempt"] = h["attempt"];
    r["provider_mock"] = h["provider_mock"];
    r["queue_entered_ms"] = *queueEntered;
    r["started_ms"] = *started;
    r["write_started_ms"] = writeStarted ? mg::Json(*writeStarted) : mg::Json(nullptr);
    r["ended_ms"] = ended;
    r["ended"] = written ? "written" : "cancelled";
    const std::int64_t jobMs = ended - *queueEntered;
    const std::int64_t queueMs = *started - *queueEntered;
    r["job_ms"] = jobMs;
    r["queue_ms"] = queueMs;
    const std::optional<std::int64_t> writeMs = written ? std::optional<std::int64_t>(*written - *writeStarted) : std::nullopt;
    r["write_ms"] = writeMs ? mg::Json(*writeMs) : mg::Json(nullptr);

    // Provider time comes only from its own marks or durations; with neither it is unknown (null), never the total.
    mg::Json firstSend = nullptr, lastAnswer = nullptr, span = nullptr, busy = nullptr, calls = nullptr;
    std::string source;
    std::int64_t spanForOther = 0;
    if (!called) {
        source = "none_sent";
        calls = std::int64_t{0};
    } else if (open) {  // the open call has no end, so no provider time can be told; that it was sent is kept
        source = "open_call";
        firstSend = *std::min_element(sends.begin(), sends.end());
        calls = static_cast<std::int64_t>(sends.size());
    } else if (!sends.empty()) {
        source = "measured";
        std::int64_t first = sends[0], last = answers[0], sum = 0;
        for (std::size_t k = 0; k < sends.size(); ++k) {
            first = std::min(first, sends[k]);
            last = std::max(last, answers[k]);
            sum += answers[k] - sends[k];
        }
        firstSend = first;
        lastAnswer = last;
        span = last - first;
        spanForOther = last - first;
        busy = sum;
        calls = static_cast<std::int64_t>(sends.size());
    } else if (!durations.empty()) {
        source = "audit_duration";
        std::int64_t sum = 0;
        for (const auto d : durations) sum += d;
        busy = sum;
        calls = static_cast<std::int64_t>(durations.size());
    } else {
        source = "unavailable";
    }
    r["provider_source"] = source;
    r["provider_first_send_ms"] = firstSend;
    r["provider_last_answer_ms"] = lastAnswer;
    r["provider_span_ms"] = span;
    r["provider_busy_ms"] = busy;
    r["provider_calls"] = calls;
    r["other_ms"] = jobMs - queueMs - spanForOther - (writeMs ? *writeMs : 0);
    return r;
}

std::string checkTiming(const mg::Json& r) {
    // 1. malformed: shape, types, nulls allowed by `ended`, and the numbers following from the marks.
    if (!r.isObject() || r.asObject().size() != kRecordFields.size()) return "malformed";
    for (const auto& k : kRecordFields)
        if (!r.contains(k)) return "malformed";
    if (r["schema"].asString() != kJobTimingSchema || !validJobId(r["job"])) return "malformed";
    if (!r["attempt"].isInt() || r["attempt"].asInt() < 1) return "malformed";
    for (const char* f : {"queue_entered_ms", "started_ms", "ended_ms", "job_ms", "queue_ms", "other_ms"})
        if (!r[f].isInt()) return "malformed";
    const std::string ended = r["ended"].asString();
    if (ended != "written" && ended != "cancelled") return "malformed";
    if (ended == "written" && (!r["write_started_ms"].isInt() || !r["write_ms"].isInt())) return "malformed";
    if (ended == "cancelled" && (!r["write_started_ms"].isNull() || !r["write_ms"].isNull())) return "malformed";
    const std::string source = r["provider_source"].asString();
    if (source != "measured" && source != "audit_duration" && source != "unavailable" && source != "none_sent" &&
        source != "open_call")
        return "malformed";
    for (const char* f : {"provider_first_send_ms", "provider_last_answer_ms", "provider_span_ms", "provider_busy_ms",
                          "provider_calls"})
        if (!intOrNull(r[f])) return "malformed";
    if (r["provider_calls"].isInt() && r["provider_calls"].asInt() < 0) return "malformed";
    if (!r["provider_mock"].isBool()) return "malformed";

    const std::int64_t qe = r["queue_entered_ms"].asInt(), st = r["started_ms"].asInt(), end = r["ended_ms"].asInt();
    const std::int64_t job = r["job_ms"].asInt(), queue = r["queue_ms"].asInt(), other = r["other_ms"].asInt();
    const auto ws = opt(r["write_started_ms"]), write = opt(r["write_ms"]);
    const auto fs = opt(r["provider_first_send_ms"]), la = opt(r["provider_last_answer_ms"]);
    const auto span = opt(r["provider_span_ms"]), busy = opt(r["provider_busy_ms"]), calls = opt(r["provider_calls"]);
    if (job != end - qe || queue != st - qe) return "malformed";
    if (write && *write != end - *ws) return "malformed";
    if (fs && la && span && *span != *la - *fs) return "malformed";
    if (other != job - queue - span.value_or(0) - write.value_or(0)) return "malformed";

    // 2. provider_copied: the provider time is the job total although the job also waited or wrote.
    const auto nearJob = [&](const std::optional<std::int64_t>& v) { return v && *v >= job - 1 && *v <= job + 1; };
    if ((nearJob(span) || nearJob(busy)) && (queue > 0 || write.value_or(0) > 0)) return "provider_copied";

    // 3. not_monotonic: a later mark earlier than an earlier one.
    if (st < qe || end < st) return "not_monotonic";
    if (ws && (*ws < st || end < *ws)) return "not_monotonic";
    if (fs && la && *la < *fs) return "not_monotonic";
    if (busy && *busy < 0) return "not_monotonic";

    // 4. provider_outside_job: a call while still queued or after the job ended.
    if ((fs && (*fs < st || *fs > end)) || (la && *la > end)) return "provider_outside_job";

    // 5. parts_exceed_job: queue + provider span + write over the job, or busy over the span.
    if (other < 0) return "parts_exceed_job";
    if (source == "measured" && busy && span && *busy > *span) return "parts_exceed_job";

    // 6. source_mismatch: provider fields not as the source allows.
    if (source == "unavailable" && (fs || la || span || busy || calls)) return "source_mismatch";
    if (source == "measured" && (!fs || !la || !span || !busy || !calls || *calls < 1)) return "source_mismatch";
    if (source == "open_call" && (ended != "cancelled" || !fs || la || span || busy || !calls || *calls < 1)) return "source_mismatch";
    if (source == "audit_duration" && (fs || la || span || !busy || !calls || *calls < 1)) return "source_mismatch";
    if (source == "none_sent" && (fs || la || span || busy || !calls || *calls != 0)) return "source_mismatch";
    return "";
}

}  // namespace mgevidence
