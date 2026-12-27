// MG-1326 (contract: specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/contracts/
// job-timing.md): job timing that keeps queue, provider and write time apart. A JobTimer takes named marks from a
// monotonic clock (injectable; steady_clock milliseconds by default), a marks file holds them as JSON lines, and
// buildRecord() turns a marks file into one `mg.evidence.job_timing/1` record. Provider time comes only from provider
// send/answer marks (`measured`) or per-call durations (`audit_duration`), never from the job's total: without either
// the provider fields stay null (`unavailable`), a job that sent nothing says `none_sent`, and a job cancelled while one call
// was still open says `open_call` (the first send and the number of sends are kept, the provider time is unknown). checkTiming() returns the
// first refusal reason of a record, or "" when it is honest. Qt-free, network-free; a record holds marks, counts and
// durations only (no prompt, answer, request id, path or credential).
#pragma once

#include "cli.h"
#include "midigenesis/core/json.h"

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mgevidence {

inline constexpr const char* kJobTimingSchema = "mg.evidence.job_timing/1";
inline constexpr const char* kJobTimingCheckSchema = "mg.evidence.job_timing_check/1";
inline constexpr const char* kJobTimingFile = "job-timing.jsonl";

// Mark names of a marks file (data-model.md). provider_call carries duration_ms instead of t_ms.
inline constexpr const char* kMarkQueueEntered = "queue_entered";
inline constexpr const char* kMarkStarted = "started";
inline constexpr const char* kMarkProviderSend = "provider_send";
inline constexpr const char* kMarkProviderAnswer = "provider_answer";
inline constexpr const char* kMarkProviderCall = "provider_call";
inline constexpr const char* kMarkWriteStarted = "write_started";
inline constexpr const char* kMarkWritten = "written";
inline constexpr const char* kMarkCancelled = "cancelled";

// Refusal reasons in their fixed order (the first failing one is reported); `duplicate` is used by record only.
inline constexpr const char* kTimingReasons[] = {"malformed", "provider_copied", "not_monotonic",
                                                 "provider_outside_job", "parts_exceed_job", "source_mismatch"};

// Thrown by buildRecord() and JobTimer::record() when the marks cannot make a record (reason `malformed`).
struct JobTimingMalformed : std::runtime_error {
    using std::runtime_error::runtime_error;
};
// The marks can be read but contradict each other in a way the finished record would hide; `reason` is the refusal.
struct JobTimingRefused : JobTimingMalformed {
    JobTimingRefused(std::string why, const std::string& message) : JobTimingMalformed(message), reason(std::move(why)) {}
    std::string reason;
};

std::int64_t steadyNowMs();

class JobTimer {
public:
    explicit JobTimer(std::function<std::int64_t()> nowMs = steadyNowMs);
    void queued();
    void started();
    void providerSend();
    void providerAnswer();
    void providerCall(std::int64_t durationMs);  // a duration only (audit latency), no placement
    void writeStarted();
    void written();
    void cancelled();
    // The marks file text (header line first) for this job attempt.
    std::string marksText(const std::string& job, std::int64_t attempt, bool providerMock, bool providerCalled) const;
    // The record built from those marks (buildRecord of marksText).
    mg::Json record(const std::string& job, std::int64_t attempt, bool providerMock, bool providerCalled) const;

private:
    void mark(const char* name);
    std::function<std::int64_t()> now_;
    std::vector<std::string> lines_;
};

// Builds the record from a marks file's text; throws JobTimingMalformed when the marks cannot make one.
mg::Json buildRecord(std::string_view marksFileText);
// "" when the record is honest, else the first refusal reason in kTimingReasons order.
std::string checkTiming(const mg::Json& record);

std::vector<Command> jobTimingCommands();  // job_timing_commands.cpp: job-timing record | check | show

}  // namespace mgevidence
