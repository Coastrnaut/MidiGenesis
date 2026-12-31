// The messages of a stdio client with a look ahead for a cancel (MG-3028).
#include "midigenesis/mcp/line_input.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "midigenesis/mcp/protocol.h"

namespace mg::mcp {

namespace {
// Reading ahead ends here: a client that writes on and on waits, as it did before, until its messages are answered.
constexpr std::size_t kMaxWaitingBytes = 4 * kMaxMessageBytes;
constexpr int kMaxReadsAhead = 64;  // for one question

std::optional<Json> cancelledRequest(const std::string& text) {
    if (text.find("notifications/cancelled") == std::string::npos) return std::nullopt;
    const auto message = Json::parse(text);
    if (!message.ok() || !message->isObject() || message->contains("id") || message.value()["method"].asString() != "notifications/cancelled") return std::nullopt;
    const Json& id = message.value()["params"]["requestId"];
    if (id.isNull()) return std::nullopt;
    return id;
}
}  // namespace

LineInput::LineInput(Read read, Ready ready) : read_(std::move(read)), ready_(std::move(ready)) {}

std::optional<LineInput::Line> LineInput::next() {
    while (lines_.empty() && !ended_) readOnce();
    if (lines_.empty()) return std::nullopt;
    Line line = std::move(lines_.front());
    lines_.pop_front();
    waiting_ -= line.text.size();
    return line;
}

bool LineInput::cancelAsked(const Json& request) {
    for (int n = 0; n < kMaxReadsAhead && !ended_ && waiting_ < kMaxWaitingBytes && ready_(); ++n) readOnce();
    return std::any_of(lines_.begin(), lines_.end(), [&](const Line& l) { return l.cancels && *l.cancels == request; });
}

void LineInput::readOnce() {
    std::vector<char> bytes(65536);
    const long got = read_(bytes.data(), bytes.size());
    if (got > 0) {
        take({bytes.data(), static_cast<std::size_t>(got)});
        return;
    }
    ended_ = true;
    if (!part_.empty()) finishLine();  // the last message may come without its newline
}

void LineInput::take(std::string_view bytes) {
    while (!bytes.empty()) {
        const std::size_t end = std::min(bytes.find('\n'), bytes.size());
        if (!partTooLong_) part_.append(bytes.substr(0, end));
        if (part_.size() > kMaxMessageBytes + 1) {  // a '\r' at the end is not counted
            partTooLong_ = true;
            part_.clear();
        }
        if (end == bytes.size()) return;
        finishLine();
        bytes.remove_prefix(end + 1);
    }
}

void LineInput::finishLine() {
    Line line;
    line.tooLong = std::exchange(partTooLong_, false);
    line.text = std::exchange(part_, {});
    line.cancels = cancelledRequest(line.text);
    waiting_ += line.text.size();
    lines_.push_back(std::move(line));
}

}  // namespace mg::mcp
