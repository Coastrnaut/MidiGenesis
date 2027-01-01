#pragma once
// MG-4774: one shared way to add a line to a log that more than one program may write to.
// Contract: specs/4774-mg-4774-shared-log-append/contracts/record-append.md. Qt-free, never throws.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

// Ruling 368: the longest wait of a step that runs in the window's own thread. Everything else waits the default below.
inline constexpr std::chrono::milliseconds kWindowRecordWait{2000};

struct RecordAppendOptions {
    std::chrono::milliseconds lockWait{10000};
    std::string lockName;             // empty: recordLockName(file)
    platform::AppendOptions append;   // test faults and the flush of appendDurable
    // MG-4916, only for a log where a line out of turn is better than none, and only for a plain line (not for a check): when the
    // lock isn't free in time, the line is added without it, after an extra line end so that it never joins a cut-off line.
    bool addWithoutLock = false;
};

// Runs while the lock is held. Returns the text to add without its last line end (more than one line is added in one
// write), an empty text when there is nothing to add, or an error, which refuses. It may read the log, but it must not
// append to the same log itself. It must also decide about a LAST line without a line end: the step ends that line before it
// adds the new one, so a text that reads as a whole line counts from then on. readRecordLines shows it.
// Not for a chained log (a line that holds the hash of the line before): there the check must refuse a cut-off end.
using RecordCheck = std::function<Result<std::string>()>;

// Lock, check, start on a fresh line when the last line was cut off, append durably, unlock. Returns the size of the log
// while the lock was still held. Errors: the check's own, io.lock_timeout, io.read (the end of the log cannot be read) and
// the codes of platform::appendDurable. Only ever adds bytes; the folder must exist.
Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const RecordCheck& check, const RecordAppendOptions& options = {});
Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const std::string& line, const RecordAppendOptions& options = {});

// One line of a log. `ended` is false only for a last text without a line end: a whole line, or one that was cut off.
struct RecordLine {
    std::size_t number = 0;  // counted from 1, empty lines included
    std::string text;        // without its line end
    bool ended = true;
};
// Every non-empty line, in order. A missing log has none. Errors: those of platform::readLimited (at most 64 MiB).
Result<std::vector<RecordLine>> readRecordLines(const std::filesystem::path& file);

// Waits for the lock, but never longer than `limit`. false: another program holds it, or it could not be made (createFailed()).
bool waitForLock(platform::NamedProcessLock& lock, std::chrono::milliseconds limit);

// The same name for every spelling of one file (relative, absolute, other letter case).
std::string recordLockName(const std::filesystem::path& file);

}  // namespace mg
