#pragma once
// MG-4774: one shared way to add a line to a log that more than one program may write to.
// Contract: specs/4774-mg-4774-shared-log-append/contracts/record-append.md. Qt-free, never throws.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

struct RecordAppendOptions {
    std::chrono::milliseconds lockWait{10000};
    std::string lockName;             // empty: recordLockName(file)
    platform::AppendOptions append;   // test faults and the flush of appendDurable
};

// Runs while the lock is held. Returns the text to add without its last line end (more than one line is added in one
// write), an empty text when there is nothing to add, or an error, which refuses. It may read the log, but it must not
// append to the same log itself.
using RecordCheck = std::function<Result<std::string>()>;

// Lock, check, start on a fresh line when the last line was cut off, append durably, unlock. Returns the size of the log
// while the lock was still held. Errors: the check's own, io.lock_timeout, io.read (the end of the log cannot be read) and
// the codes of platform::appendDurable. Only ever adds bytes; the folder must exist.
Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const RecordCheck& check, const RecordAppendOptions& options = {});
Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const std::string& line, const RecordAppendOptions& options = {});

// The same name for every spelling of one file (relative, absolute, other letter case).
std::string recordLockName(const std::filesystem::path& file);

}  // namespace mg
