// MG-175 streaming: bounded SSE decoder and Claude Messages stream accumulator. No Qt, no network.
#include "midigenesis/ai/stream.h"

#include "midigenesis/ai/toolloop.h"

namespace mg::ai {

// ---------------- SSE decoder ----------------
bool SseDecoder::feed(std::string_view chunk, std::vector<SseEvent>& out) {
    if (failed_) return false;
    if (skipLf_ && !chunk.empty()) {  // the previous chunk ended with CR: a leading LF completes that CRLF
        if (chunk.front() == '\n') chunk.remove_prefix(1);
        skipLf_ = false;
    }
    buf_.append(chunk.data(), chunk.size());
    if (!bomChecked_ && buf_.size() >= 3) {
        if (buf_.compare(0, 3, "\xEF\xBB\xBF") == 0) buf_.erase(0, 3);
        bomChecked_ = true;
    }
    std::size_t start = 0;
    for (std::size_t i = 0; i < buf_.size(); ++i) {
        const char c = buf_[i];
        if (c != '\n' && c != '\r') continue;
        line(std::string_view(buf_).substr(start, i - start), out);
        if (failed_) return false;
        if (c == '\r') {
            if (i + 1 < buf_.size()) {
                if (buf_[i + 1] == '\n') ++i;
            } else {
                skipLf_ = true;  // CR at the end of this chunk; an LF may follow in the next one
            }
        }
        start = i + 1;
    }
    buf_.erase(0, start);
    if (buf_.size() > max_) {
        failed_ = true;
        error_ = "stream line exceeds " + std::to_string(max_) + " bytes";
        return false;
    }
    return true;
}

void SseDecoder::line(std::string_view l, std::vector<SseEvent>& out) {
    if (l.empty()) {  // dispatch
        if (hasData_) out.push_back({event_, data_});
        event_.clear();
        data_.clear();
        hasData_ = false;
        return;
    }
    if (l.front() == ':') return;  // comment
    const auto colon = l.find(':');
    std::string_view field = colon == std::string_view::npos ? l : l.substr(0, colon);
    std::string_view value = colon == std::string_view::npos ? std::string_view() : l.substr(colon + 1);
    if (!value.empty() && value.front() == ' ') value.remove_prefix(1);
    if (field == "event") event_.assign(value);
    else if (field == "data") {
        if (hasData_) data_ += '\n';
        data_.append(value.data(), value.size());
        hasData_ = true;
        if (data_.size() > max_) {
            failed_ = true;
            error_ = "stream event exceeds " + std::to_string(max_) + " bytes";
        }
    }
    // id, retry and unknown fields are ignored
}

// ---------------- Messages stream accumulator ----------------
namespace {
FailureKind kindForErrorType(const std::string& t) {
    if (t == "overloaded_error") return FailureKind::Overloaded;
    if (t == "rate_limit_error") return FailureKind::RateLimited;
    if (t == "timeout_error") return FailureKind::Timeout;
    if (t == "authentication_error") return FailureKind::Authentication;
    if (t == "permission_error") return FailureKind::Permission;
    if (t == "invalid_request_error") return FailureKind::InvalidRequest;
    if (t == "not_found_error") return FailureKind::NotFound;
    if (t == "billing_error") return FailureKind::SpendLimit;
    return FailureKind::ServerError;
}
std::string clip(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(0, n) + "..." : s; }
}  // namespace

bool MessageStreamAccumulator::fail(FailureKind k, const std::string& code, const std::string& msg) {
    state_ = State::Failed;
    failure_ = makeFailure(k, code, msg);
    arrived_ = std::move(text_);  // MG-4260 FR-033: only for showing it to the person who paid for it
    text_.clear();  // no preview survives a failure
    return false;
}

// The counts of one message; those of a later message replace the earlier ones. The usage is reported only when every
// count is an integer of 0 or more (MG-1134 FR-027) and the question has a token, new or from the cache (MG-5240). A count left out or null changes nothing: a cache count then stays
// 0. The output count is final only in the closing message (message_delta), so the first value is not read.
void MessageStreamAccumulator::readUsage(const Json& usage, bool closing) {
    const auto read = [](const Json& value, std::int64_t& count, bool& ok) {
        if (value.isNull()) return;
        ok = value.isInt() && value.asInt() >= 0;
        count = ok ? value.asInt() : 0;
    };
    read(usage["input_tokens"], usage_.inputTokens, inputKnown_);
    if (closing) read(usage["output_tokens"], usage_.outputTokens, outputKnown_);
    read(usage["cache_creation_input_tokens"], usage_.cacheCreationInputTokens, cacheWriteOk_);
    read(usage["cache_read_input_tokens"], usage_.cacheReadInputTokens, cacheReadOk_);
    if (const Json& detail = usage["cache_creation"]; detail.isObject())
        read(detail["ephemeral_1h_input_tokens"], usage_.cacheCreation1hInputTokens, cacheHourOk_);
    else if (!detail.isNull())
        cacheHourOk_ = false;
    const bool asked = usage_.inputTokens > 0 || usage_.cacheCreationInputTokens > 0 || usage_.cacheReadInputTokens > 0;
    usage_.reported = asked && inputKnown_ && outputKnown_ && cacheWriteOk_ && cacheReadOk_ && cacheHourOk_;
}

bool MessageStreamAccumulator::onEvent(const SseEvent& e) {
    if (state_ == State::Failed) return false;
    ++events_;
    total_ += e.data.size() + e.event.size();
    if (total_ > lim_.maxTotalBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "stream exceeds its size bound");
    Json::Limits jl;
    jl.maxBytes = 1024 * 1024 + lim_.maxToolInputBytes;
    jl.maxDepth = 64;
    auto parsed = Json::parse(e.data, jl);
    if (!parsed || !parsed.value().isObject()) return fail(FailureKind::MalformedResponse, "stream.malformed", "event data is not a JSON object");
    const Json& d = parsed.value();
    const std::string type = d["type"].asString();
    if (!e.event.empty() && e.event != type) return fail(FailureKind::MalformedResponse, "stream.malformed", "event name and data type differ");
    if (type == "ping") { ++pings_; return true; }
    if (type == "error") {
        const Json& err = d["error"];
        const std::string et = err["type"].asString();
        fail(kindForErrorType(et), "claude." + (et.empty() ? std::string("stream_error") : clip(et, 64)),
             "error event in stream: " + clip(et, 64) + ": " + clip(err["message"].asString(), 300));
        // The answer had started (HTTP 200). Without a status an invalid request counts as refused before the send. The
        // other kinds keep none: the retry rule reads the status of a server error.
        if (failure_.kind == FailureKind::InvalidRequest) failure_.httpStatus = 200;
        // A rate limit is the one failure that is sent again without asking: not when its answer had started.
        if (failure_.kind == FailureKind::RateLimited) failure_.retryable = false;
        return false;
    }
    if (state_ == State::Complete) return true;  // trailing events after message_stop are ignored
    if (type == "message_start") {
        if (state_ != State::Waiting) return fail(FailureKind::MalformedResponse, "stream.protocol", "duplicate message_start");
        const Json& m = d["message"];
        model_ = m["model"].asString();
        id_ = m["id"].asString();
        const Json& u = m["usage"];
        if (u.isObject()) {
            readUsage(u, false);
            usage_.serviceTier = knownServiceTier(u["service_tier"].asString());
        }
        state_ = State::InMessage;
        return true;
    }
    const bool known = type == "content_block_start" || type == "content_block_delta" || type == "content_block_stop" || type == "message_delta" ||
                       type == "message_stop";
    if (!known) return true;  // documented: new event types may be added; ignore gracefully
    if (state_ != State::InMessage) return fail(FailureKind::MalformedResponse, "stream.protocol", type + " before message_start");
    if (type == "content_block_start") {
        const auto idx = d["index"].asInt(-1);
        if (idx != static_cast<std::int64_t>(blocks_.size())) return fail(FailureKind::MalformedResponse, "stream.protocol", "content block index out of order");
        if (blocks_.size() >= lim_.maxBlocks) return fail(FailureKind::MalformedResponse, "stream.too_large", "too many content blocks");
        const Json& cb = d["content_block"];
        Block b;
        b.type = cb["type"].asString();
        if (b.type == "text") {
            b.text = cb["text"].asString();
            text_ += b.text;
        } else if (b.type == "tool_use") {
            b.id = cb["id"].asString();
            b.name = cb["name"].asString();
        } else if (b.type == "thinking") {  // MG-1214
            b.text = cb["thinking"].asString();
            b.signature = cb["signature"].asString();
            thinkingBytes_ += b.text.size();
        } else if (b.type == "redacted_thinking") {
            b.data = cb["data"].asString();
            thinkingBytes_ += b.data.size();
        }
        if (thinkingBytes_ > lim_.maxTextBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "streamed thinking exceeds its bound");
        blocks_.push_back(std::move(b));
        return true;
    }
    if (type == "content_block_delta" || type == "content_block_stop") {
        const auto idx = d["index"].asInt(-1);
        if (idx < 0 || idx >= static_cast<std::int64_t>(blocks_.size()) || !blocks_[static_cast<std::size_t>(idx)].open)
            return fail(FailureKind::MalformedResponse, "stream.protocol", "event for an unknown or closed content block");
        Block& b = blocks_[static_cast<std::size_t>(idx)];
        if (type == "content_block_delta") {
            const Json& delta = d["delta"];
            const std::string dt = delta["type"].asString();
            if (dt == "text_delta" && b.type == "text") {
                const std::string t = delta["text"].asString();
                b.text += t;
                text_ += t;
                if (text_.size() > lim_.maxTextBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "streamed text exceeds its bound");
            } else if (dt == "input_json_delta" && b.type == "tool_use") {
                b.json += delta["partial_json"].asString();
                if (b.json.size() > lim_.maxToolInputBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "tool input exceeds its bound");
            } else if (dt == "thinking_delta" && b.type == "thinking") {  // MG-1214: kept opaque, never user-visible text
                const std::string t = delta["thinking"].asString();
                b.text += t;
                thinkingBytes_ += t.size();
                if (thinkingBytes_ > lim_.maxTextBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "streamed thinking exceeds its bound");
            } else if (dt == "signature_delta" && b.type == "thinking") {
                b.signature += delta["signature"].asString();
                if (b.signature.size() > lim_.maxTextBytes) return fail(FailureKind::MalformedResponse, "stream.too_large", "streamed thinking exceeds its bound");
            }
            // citations_delta and future delta types are not user-visible text
            return true;
        }
        b.open = false;
        if (b.type == "tool_use") {
            Json::Limits tl;
            tl.maxBytes = lim_.maxToolInputBytes;
            tl.maxDepth = 64;
            auto in = Json::parse(b.json.empty() ? std::string("{}") : b.json, tl);  // parsed only once the block is complete
            // MG-1954: the stop reason arrives later (message_delta), so a tool input that does not parse is decided in
            // result(); the first such block is kept and wins over any later failure.
            if (!in || !in.value().isObject()) {
                if (!cutInput_) cutTool_ = b.name;
                cutInput_ = true;
                b.input = Json::object();
                return true;
            }
            b.input = in.value();
            b.parsed = true;
        }
        return true;
    }
    if (type == "message_delta") {
        const Json& delta = d["delta"];
        if (delta["stop_reason"].isString()) stopRaw_ = delta["stop_reason"].asString();
        if (delta["stop_details"].isObject()) stopCategory_ = delta["stop_details"]["category"].asString();
        if (const Json& u = d["usage"]; u.isObject()) readUsage(u, true);  // documented as cumulative: replace, never add
        return true;
    }
    // message_stop
    for (const auto& b : blocks_)
        if (b.open) return fail(FailureKind::MalformedResponse, "stream.protocol", "message_stop with an open content block");
    state_ = State::Complete;
    return true;
}

std::string MessageStreamAccumulator::arrivedText() const {
    std::string out = state_ == State::Failed ? arrived_ : text_;
    for (const auto& b : blocks_)
        if (b.type == "tool_use") addToolCallWords(out, b.name, b.parsed ? b.input.dump() : b.json);
    return out;
}

StructuredResponse MessageStreamAccumulator::result() const {
    StructuredResponse r;
    r.refusedText = arrivedText();  // MG-5293 FR-007a: handed over whenever the answer isn't used; emptied below when it is
    r.model = model_;  // MG-5239 FR-030: whatever comes of the answer, it costs this model's price
    // MG-5240: a whole answer that is refused below keeps its counts, but not as a given usage: the higher of them and the worst case
    // is booked. An answer that isn't whole names none.
    const auto keepCounts = [&] {
        r.usage = usage_;
        r.usage.reported = false;
    };
    if (cutInput_) {  // MG-1954: the shared rule; an incomplete stream keeps the old code
        if (state_ == State::Complete) keepCounts();
        const StopReason stop = state_ == State::Complete ? parseStopReason(stopRaw_) : StopReason::None;
        r.failure = toolArgumentsFailure(stop, stopRaw_, "stream.malformed", "tool input is not a JSON object", cutTool_);
        if (r.failure.code == "tool.arguments_truncated") {
            r.usage = usage_;  // spent tokens stay visible to the budget
            r.failure.httpStatus = 200;  // MG-5240: an answer that arrived; without a status it counts as stopped before the send
        }
        return r;
    }
    if (state_ == State::Failed) {
        r.failure = failure_;
        return r;
    }
    if (state_ != State::Complete) {
        r.failure = makeFailure(FailureKind::MalformedResponse, "stream.incomplete", "the stream ended before message_stop; the answer is not complete");
        return r;
    }
    bool thinking = false;
    std::vector<Json> kept;  // MG-1214: the same blocks the non-streamed parser keeps, in order
    for (const auto& b : blocks_) {
        Json block = Json::object();
        block["type"] = b.type;
        if (b.type == "text") {
            r.text += b.text;
            block["text"] = b.text;
        } else if (b.type == "tool_use") {
            r.toolCalls.push_back({b.id, b.name, b.input});
            block["id"] = b.id;
            block["name"] = b.name;
            block["input"] = b.input;
        } else if (b.type == "thinking") {
            thinking = true;
            block["thinking"] = b.text;
            block["signature"] = b.signature;
        } else if (b.type == "redacted_thinking") {
            thinking = true;
            block["data"] = b.data;
        } else continue;
        kept.push_back(std::move(block));
    }
    if (thinking) r.contentBlocks = std::move(kept);
    if (auto f = validateToolCalls(r.toolCalls)) {
        r.text.clear();
        r.toolCalls.clear();
        r.contentBlocks.clear();
        r.failure = *f;
        keepCounts();
        return r;
    }
    r.stopReasonRaw = stopRaw_;
    r.stopReason = parseStopReason(stopRaw_);
    r.usage = usage_;
    if (r.stopReason == StopReason::Refusal) {
        r.text.clear();
        r.toolCalls.clear();
        r.contentBlocks.clear();
        r.failure = makeFailure(FailureKind::Refusal, "claude.refusal",
                                stopCategory_.empty() ? std::string("the model declined the request") : "the model declined the request (category: " + clip(stopCategory_, 64) + ")");
        return r;
    }
    r.ok = true;
    r.refusedText.clear();
    return r;
}

}  // namespace mg::ai
