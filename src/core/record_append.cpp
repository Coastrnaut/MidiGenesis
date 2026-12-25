// MG-4774: see include/midigenesis/core/record_append.h. Taken out of CallIdentityLog (MG-1228).
#include "midigenesis/core/record_append.h"

#include <fstream>
#include <system_error>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg {
namespace {

bool waitFor(platform::NamedProcessLock& lock, std::chrono::milliseconds limit) {
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!lock.acquire(false)) {
        if (lock.createFailed() || std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

}  // namespace

std::string recordLockName(const std::filesystem::path& file) {
    std::error_code ec;
    const auto full = std::filesystem::weakly_canonical(std::filesystem::absolute(file, ec), ec);
    std::string name = pathToUtf8(ec ? file : full);
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return "mg-record-" + sha256Hex(name).substr(0, 24);
}

Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const RecordCheck& check, const RecordAppendOptions& options) {
    using R = Result<std::uintmax_t>;
    platform::NamedProcessLock lock(options.lockName.empty() ? recordLockName(file) : options.lockName);
    if (!waitFor(lock, options.lockWait)) return R::fail("io.lock_timeout", "another program is using this log; nothing was written");
    auto text = check();
    if (!text.ok()) return R(text.error());

    std::error_code ec;
    std::uintmax_t size = 0;
    const bool there = std::filesystem::exists(file, ec);
    if (!ec && there) size = std::filesystem::file_size(file, ec);
    const auto unreadable = [] { return R::fail("io.read", "the end of the log could not be read; nothing was written"); };
    if (ec) return unreadable();
    if (text.value().empty()) return size;

    std::string bytes;
    if (size > 0) {
        std::ifstream in(file, std::ios::binary);
        char last = 0;
        if (!in.seekg(-1, std::ios::end) || !in.get(last)) return unreadable();
        if (last != '\n') bytes = "\n";  // never glue onto a cut-off line; its text stays as it is
    }
    bytes += text.value() + "\n";
    if (auto st = platform::appendDurable(file, bytes, options.append); !st.ok()) return R(st.error());
    return size + bytes.size();
}

Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const std::string& line, const RecordAppendOptions& options) {
    return appendRecordLine(file, [&line]() -> Result<std::string> { return line; }, options);
}

}  // namespace mg
