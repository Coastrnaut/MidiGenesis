// The system's lock of one record file can't be made while this lives: its name is taken by a thing of another kind. Tests only.
#pragma once

#include <filesystem>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/record_append.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mgtest {

class LockNameTaken {
public:
    explicit LockNameTaken(const std::string& file) {
        const std::string name = mg::recordLockName(mg::pathFromUtf8(file));
#if defined(_WIN32)
        event_ = ::CreateEventA(nullptr, TRUE, FALSE, ("Local\\" + name).c_str());
#else
        folder_ = std::filesystem::temp_directory_path() / ("midigenesis-" + name + ".lock");
        std::error_code ec;
        made_ = std::filesystem::create_directory(folder_, ec);
#endif
    }
    ~LockNameTaken() {
#if defined(_WIN32)
        if (event_) ::CloseHandle(event_);
#else
        std::error_code ec;
        std::filesystem::remove(folder_, ec);
#endif
    }
#if defined(_WIN32)
    bool taken() const { return event_ != nullptr; }
#else
    bool taken() const { return made_; }
#endif
    LockNameTaken(const LockNameTaken&) = delete;
    LockNameTaken& operator=(const LockNameTaken&) = delete;

private:
#if defined(_WIN32)
    HANDLE event_ = nullptr;
#else
    std::filesystem::path folder_;
    bool made_ = false;
#endif
};

}  // namespace mgtest
