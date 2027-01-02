#pragma once
// MG-3028: the messages of a stdio client, one per line, for a host that answers one at a time. While an answer is being made,
// cancelAsked() reads what has already arrived, never waiting, and tells whether the client cancelled that request
// (notifications/cancelled). Every message still comes once and in its order from next(). For one thread.
#include <cstddef>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/json.h"

namespace mg::mcp {

class LineInput {
public:
    struct Line {
        std::string text;      // without the newline; empty when tooLong
        bool tooLong = false;  // more than kMaxMessageBytes
        std::optional<Json> cancels;  // the id of the request this message cancels
    };
    // `read` waits for input, writes at most `room` bytes and returns their number, 0 or less at the end. `ready`: `read`
    // would not wait now.
    using Read = std::function<long(char* to, std::size_t room)>;
    using Ready = std::function<bool()>;
    LineInput(Read read, Ready ready);

    std::optional<Line> next();  // waits; nullopt at the end of the input
    bool cancelAsked(const Json& request);

private:
    void readOnce();
    void take(std::string_view bytes);
    void finishLine();
    Read read_;
    Ready ready_;
    std::deque<Line> lines_;
    std::string part_;  // of the message whose newline has not come
    bool partTooLong_ = false, ended_ = false;
    std::size_t waiting_ = 0;  // bytes in lines_
};

}  // namespace mg::mcp
