// MG-5245: another program has a file open for a while. A handle of this process stops a replacement, a rename or a removal exactly as
// one of another program does (Windows). On Linux and macOS an open file stops nothing; there only the time passes.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

namespace mg::test {

enum class Shares { Everything, ReadWrite, Read, Nothing, Unseen };  // what the other program lets others do; Nothing: they can't even read;
// Unseen: it reads only the attributes, which no other opening of the file notices, but the folder can't be renamed

class HeldFile {
public:
    using Clock = std::chrono::steady_clock;
    HeldFile(const std::filesystem::path& file, Shares shares, std::chrono::milliseconds howLong) : until_(Clock::now() + howLong) {
#ifdef _WIN32
        const DWORD share = shares == Shares::Everything ? FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE
                            : shares == Shares::ReadWrite ? FILE_SHARE_READ | FILE_SHARE_WRITE
                            : shares == Shares::Read      ? FILE_SHARE_READ
                                                          : 0;
        // The program under test may be using the file in this instant; a scanner would come back, too.
        for (int i = 0; i < 400 && handle_ == INVALID_HANDLE_VALUE; ++i) {
            handle_ = CreateFileW(file.c_str(), shares == Shares::Unseen ? FILE_READ_ATTRIBUTES : GENERIC_READ, share, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);  // the flag: a folder, too
            if (handle_ == INVALID_HANDLE_VALUE) Sleep(5);
        }
        held_ = handle_ != INVALID_HANDLE_VALUE;
        until_ = Clock::now() + howLong;
#else
        (void)shares;
        held_ = std::filesystem::exists(file);
#endif
        thread_ = std::thread([this] {
            while (!released_ && Clock::now() < until_) std::this_thread::sleep_until((std::min)(until_, Clock::now() + std::chrono::milliseconds(5)));
#ifdef _WIN32
            if (handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_);
#endif
            ended_ = Clock::now();
        });
    }
    HeldFile(const HeldFile&) = delete;
    HeldFile& operator=(const HeldFile&) = delete;
    ~HeldFile() { release(); }  // the test is done with it: a hold planned for longer ends here
    bool held() const { return held_; }             // false: the test itself failed
    Clock::time_point until() const { return until_; }  // the file is free from here on
    long long lateMs() {    // how much later than planned the file really was let go; waits for it
        wait();
        return std::chrono::duration_cast<std::chrono::milliseconds>(ended_ - until_).count();
    }
    void release() {  // earlier than planned
        released_ = true;
        wait();
    }
    void wait() {
        if (thread_.joinable()) thread_.join();
    }

private:
    Clock::time_point until_, ended_;
    bool held_ = false;
    std::atomic<bool> released_{false};
#ifdef _WIN32
    HANDLE handle_ = INVALID_HANDLE_VALUE;
#endif
    std::thread thread_;
};

#ifdef _WIN32
inline constexpr bool kHoldsBlock = true;
#else
inline constexpr bool kHoldsBlock = false;
#endif

}  // namespace mg::test
