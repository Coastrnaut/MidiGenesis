// MG-966 (Round 7 HA): the OK-line report shared by converted tests (equivalence-checklist.md section 6).
// Each check carries the assertion id of the file's assertion map. finish() prints one `FAIL <id>: <message>` line per
// failed check and the `<name>: OK checks=<n>` line only when no check failed, so a CTest whose pass condition is that
// line can never pass silently. Product-free: standard library only.
#pragma once

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace mgh {

class Report {
public:
    explicit Report(std::string name) : name_(std::move(name)) {}

    // Records one assertion; returns cond so callers can stop early on a failed precondition.
    bool check(bool cond, const std::string& id, const std::string& message = std::string()) {
        ++checks_;
        if (!cond) {
            failures_.push_back(id + ": " + message);
        }
        return cond;
    }

    // Exact equality of two printable values (strings or integers).
    template <typename A, typename B>
    bool equal(const A& actual, const B& expected, const std::string& id) {
        const bool ok = actual == expected;
        if (ok) {
            return check(true, id);
        }
        return check(false, id, "got [" + toText(actual) + "] expected [" + toText(expected) + "]");
    }

    int failures() const { return static_cast<int>(failures_.size()); }
    int checks() const { return checks_; }

    // Prints the failures, or the OK line when there are none; returns the process exit code (0 or 1).
    int finish() const {
        for (const auto& f : failures_) {
            std::printf("FAIL %s\n", f.c_str());
        }
        if (!failures_.empty() || checks_ == 0) {
            if (checks_ == 0) {
                std::printf("FAIL %s: no checks ran\n", name_.c_str());
            }
            std::printf("%s: FAILED %d of %d checks\n", name_.c_str(), static_cast<int>(failures_.size()), checks_);
            std::fflush(stdout);
            return 1;
        }
        std::printf("%s: OK checks=%d\n", name_.c_str(), checks_);
        std::fflush(stdout);
        return 0;
    }

private:
    static std::string toText(const std::string& s) { return s; }
    static std::string toText(const char* s) { return s ? std::string(s) : std::string("(null)"); }
    static std::string toText(bool b) { return b ? "true" : "false"; }
    template <typename T>
    static std::string toText(const T& v) {
        return std::to_string(v);
    }

    std::string name_;
    int checks_ = 0;
    std::vector<std::string> failures_;
};

}  // namespace mgh
