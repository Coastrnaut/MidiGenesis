#pragma once
// Streaming responses (MG-175). Pure C++20, no Qt, no network: a bounded server-sent-events decoder that accepts
// arbitrarily fragmented input (split lines, split CRLF, split UTF-8) and an accumulator for the Claude Messages
// streaming event flow (message_start, content_block_start/delta/stop, message_delta, message_stop; ping and
// unknown event types ignored; error events end the stream). A stream that did not reach message_stop never
// yields a successful response: partial text is available for display only and is never returned as a result.
// Event facts verified against the official streaming documentation on 2026-11-30
// (specs/175-mg-175-streaming-and-cancellation/research.md).
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"

namespace mg::ai {

struct SseEvent {
    std::string event;  // "" when the stream gave no event name
    std::string data;   // data lines joined with '\n'
};

class SseDecoder {
public:
    explicit SseDecoder(std::size_t maxEventBytes = 1024 * 1024) : max_(maxEventBytes) {}
    // Appends every completed event to `out`. Returns false (and stays failed) when an event or line exceeds the
    // bound. Lines may end with LF, CRLF or CR; comment lines (":") and id/retry fields are ignored.
    bool feed(std::string_view chunk, std::vector<SseEvent>& out);
    bool failed() const { return failed_; }
    const std::string& error() const { return error_; }
    bool idle() const { return buf_.empty() && data_.empty() && event_.empty() && !hasData_; }

private:
    void line(std::string_view l, std::vector<SseEvent>& out);
    std::string buf_, event_, data_;
    bool hasData_ = false, failed_ = false, bomChecked_ = false, skipLf_ = false;
    std::size_t max_;
    std::string error_;
};

struct StreamLimits {
    std::size_t maxTotalBytes = 8 * 1024 * 1024;
    std::size_t maxBlocks = 256;
    std::size_t maxTextBytes = 4 * 1024 * 1024;
    std::size_t maxToolInputBytes = 1024 * 1024;
};

class MessageStreamAccumulator {
public:
    enum class State { Waiting, InMessage, Complete, Failed };
    explicit MessageStreamAccumulator(StreamLimits limits = {}) : lim_(limits) {}
    // Returns false once the stream failed (protocol violation, bound exceeded or an error event).
    bool onEvent(const SseEvent& e);
    State state() const { return state_; }
    bool complete() const { return state_ == State::Complete; }
    const std::string& partialText() const { return text_; }  // preview only, never a result
    // MG-4260 FR-033, MG-5293: the words that have come: the text, then each tool call with its name and its input as far as it came.
    // For StructuredResponse::refusedText only. Private reasoning is never in it.
    std::string arrivedText() const;
    const std::string& model() const { return model_; }  // MG-5239: from the first event on, also when the stream breaks off
    int pings() const { return pings_; }
    int eventsSeen() const { return events_; }
    // Successful only after message_stop with every block closed; refusal -> failure kind refusal; otherwise a
    // failure (stream.incomplete when the stream ended early). Partial content is never `text`; it is in `refusedText`.
    StructuredResponse result() const;
    const ProviderFailure& failure() const { return failure_; }

private:
    struct Block {
        std::string type;
        std::string text, id, name, json;
        std::string signature, data;  // MG-1214: thinking signature; redacted_thinking data
        bool open = true;
        bool parsed = false;  // tool_use: `input` holds the whole input
        Json input;
    };
    bool fail(FailureKind k, const std::string& code, const std::string& msg);
    void readUsage(const Json& usage, bool closing);
    StreamLimits lim_;
    State state_ = State::Waiting;
    std::vector<Block> blocks_;
    std::string text_, arrived_, model_, id_, stopRaw_, stopCategory_;
    std::size_t thinkingBytes_ = 0;  // MG-1214: thinking counts against maxTextBytes but is never in text_
    TokenUsage usage_;
    bool inputKnown_ = false, outputKnown_ = false;  // a usable count arrived
    bool cacheWriteOk_ = true, cacheReadOk_ = true, cacheHourOk_ = true;  // false: the count is there but unusable
    std::size_t total_ = 0;
    int pings_ = 0, events_ = 0;
    ProviderFailure failure_;
    bool cutInput_ = false;  // MG-1954: a tool input did not parse (decided in result())
    std::string cutTool_;
};

}  // namespace mg::ai
