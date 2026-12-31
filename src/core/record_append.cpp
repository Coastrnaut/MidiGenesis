// MG-4774: see include/midigenesis/core/record_append.h. Taken out of CallIdentityLog (MG-1228).
#include "midigenesis/core/record_append.h"

#include <fstream>
#include <system_error>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg {

bool waitForLock(platform::NamedProcessLock& lock, std::chrono::milliseconds limit) {
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!lock.acquire(false)) {
        if (lock.createFailed() || std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

std::string recordLockName(const std::filesystem::path& file) {
    std::error_code ec;
    const auto full = std::filesystem::weakly_canonical(std::filesystem::absolute(file, ec), ec);
    // Another program may be replacing the file at this moment, and then it can't be asked: its folder and its name are the same one name.
    std::error_code moved;
    const auto parts = ec ? std::filesystem::weakly_canonical(std::filesystem::absolute(file, moved).parent_path(), moved) / file.filename() : full;
    std::string name = pathToUtf8(ec && moved ? file : parts);
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return "mg-record-" + sha256Hex(name).substr(0, 24);
}

Result<std::uintmax_t> appendRecordLine(const std::filesystem::path& file, const RecordCheck& check, const RecordAppendOptions& options) {
    using R = Result<std::uintmax_t>;
    platform::NamedProcessLock lock(options.lockName.empty() ? recordLockName(file) : options.lockName);
    if (!waitForLock(lock, options.lockWait))
        return R::fail("io.lock_timeout", lock.createFailed() ? "the lock of this log could not be made; nothing was written"
                                                              : "another program is using this log; nothing was written");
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
    auto added = appendRecordLine(file, [&line]() -> Result<std::string> { return line; }, options);
    if (added.ok() || !options.addWithoutLock || added.error().code != "io.lock_timeout") return added;
    if (auto st = platform::appendDurable(file, "\n" + line + "\n", options.append); !st.ok()) return st.error();
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    return ec ? std::uintmax_t{0} : size;
}

Result<std::vector<RecordLine>> readRecordLines(const std::filesystem::path& file) {
    std::vector<RecordLine> out;
    std::error_code ec;
    if (!std::filesystem::exists(file, ec) && !ec) return out;
    auto read = platform::readLimited(file, std::size_t{64} << 20);
    if (!read.ok()) return read.error();
    const std::string& text = read.value();
    std::size_t number = 0;
    for (std::size_t pos = 0; pos < text.size();) {
        const auto nl = text.find('\n', pos);
        const bool ended = nl != std::string::npos;
        std::string line = text.substr(pos, ended ? nl - pos : std::string::npos);
        pos = ended ? nl + 1 : text.size();
        ++number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back({number, std::move(line), ended});
    }
    return out;
}

}  // namespace mg
