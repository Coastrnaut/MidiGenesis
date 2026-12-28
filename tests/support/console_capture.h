// What this process prints (stdout and stderr) while the object lives, in a file. Tests only.
#pragma once

#include <cstdio>
#include <string>
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace mgtest {

class PrintedText {
public:
    explicit PrintedText(const std::string& file) {
        std::fflush(stdout);
        std::fflush(stderr);
        out_ = copyOf(1);
        err_ = copyOf(2);
        file_ = std::fopen(file.c_str(), "wb");
        if (file_) {
            put(numberOf(file_), 1);
            put(numberOf(file_), 2);
        }
    }
    ~PrintedText() {
        std::fflush(stdout);
        std::fflush(stderr);
        put(out_, 1);
        put(err_, 2);
        shut(out_);
        shut(err_);
        if (file_) std::fclose(file_);
    }
    PrintedText(const PrintedText&) = delete;
    PrintedText& operator=(const PrintedText&) = delete;

private:
#if defined(_WIN32)
    static int copyOf(int n) { return _dup(n); }
    static void put(int from, int to) { (void)_dup2(from, to); }
    static void shut(int n) { (void)_close(n); }
    static int numberOf(std::FILE* f) { return _fileno(f); }
#else
    static int copyOf(int n) { return dup(n); }
    static void put(int from, int to) { (void)!dup2(from, to); }
    static void shut(int n) { (void)close(n); }
    static int numberOf(std::FILE* f) { return fileno(f); }
#endif
    int out_ = -1, err_ = -1;
    std::FILE* file_ = nullptr;
};

}  // namespace mgtest
