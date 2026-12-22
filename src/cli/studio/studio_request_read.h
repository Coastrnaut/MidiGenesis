#pragma once
// MG-2215 (RS-014 residual): the bounded read of a request document from standard input (`--request -`), shared by
// `midigenesis_ws command`, `midigenesis_ws studio` and `midigenesis_studio_core studio`. The read stops after
// maxBytes + 1 bytes (oversize) or when the time limit passes (timeout) without waiting for end of input.
// Contract: specs/2215-mg-2215-rs-014-residual-cmdcommand-src-cli-ws-ws-cli-cpp-1603-1605-r/contracts/request-read.md.
// Qt-free (mg_studio_cli).
#include <chrono>
#include <cstddef>
#include <iosfwd>
#include <string>

namespace mg::studio {

// The documented time limit for a standard-input request, from the start of the read.
inline constexpr int kRequestReadSeconds = 30;
inline constexpr const char* kRequestTimeoutCode = "ws.command.timeout";
inline constexpr const char* kRequestTimeoutMessage =
    "the request did not arrive on standard input within 30 seconds; nothing was executed";

enum class RequestReadOutcome { complete, oversize, timeout };

struct RequestRead {
    RequestReadOutcome outcome = RequestReadOutcome::complete;
    std::string text;  // the request, only when outcome is complete; otherwise empty (partial bytes discarded)
};

// Reads `in` to end of input, but never more than maxBytes + 1 bytes (then: oversize; exactly maxBytes is complete)
// and never longer than `limit` (then: timeout). A read error counts as end of input. On timeout the reading thread
// is left blocked on `in`, which must outlive the process (standard input does); requestReaderAbandoned() is then
// true and the program should end with std::_Exit after flushing its output.
RequestRead readBoundedRequest(std::istream& in, std::size_t maxBytes, std::chrono::milliseconds limit);

// The default limit (kRequestReadSeconds).
RequestRead readBoundedRequest(std::istream& in, std::size_t maxBytes);

// True once a read was given up on a timeout in this process.
bool requestReaderAbandoned();

}  // namespace mg::studio
