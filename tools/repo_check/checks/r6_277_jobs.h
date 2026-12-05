#pragma once
// Batch R6-277 (MG-853): the job protocol that lets a check compare the output of product programs although
// mg_repo_check itself starts no process (MG-836 rule), plus the Python text helpers the four ported documentation
// checks share. Header-only and batch-local; portable standard C++20; no process start, no network.
//
// Protocol (driver tests/repo_check/drivers/r6-277-jobs.cmake, run as `cmake -P`):
//   1. The driver empties <work>, then calls `mg_repo_check <check> --root R --work <work> --round N <args>`.
//   2. A check asks for a program run with Jobs::get(id, cwd, argv, stdin). When <work>/results/<id>.rc exists the
//      captured result is returned; otherwise the job is queued and the check stops that branch of its evaluation.
//   3. Jobs::finish(): when jobs were queued, <work>/round-<N>/jobs.json is written and the check exits 3 (nothing
//      else is printed; defects of an incomplete pass are discarded). The driver runs every job in order with
//      execute_process (stdout, stderr and exit code to <work>/results/<id>.out|.err|.rc) and calls the check again
//      with N + 1. Any other exit ends the loop; the test passes on 0.
// Ids are deterministic ([A-Za-z0-9_.-]), so later rounds find the results of earlier ones (MCP pagination, self-test
// trees built from product output).
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check::r277 {

namespace fs = std::filesystem;

inline constexpr int kExitJobsPending = 3;  // between mg_repo_check and its job driver only; never reaches CTest

// ---------------------------------------------------------------------------------------------- small text helpers

inline bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f' || (c >= '\x1c' && c <= '\x1f');
}

inline std::string readBytes(const fs::path& p, bool* ok = nullptr) {
    std::ifstream in(p, std::ios::binary);
    if (ok) *ok = static_cast<bool>(in);
    if (!in) return {};
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

inline bool writeBytes(const fs::path& p, std::string_view bytes) {
    std::error_code ec;
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

// Path.read_text(encoding="utf-8"): CRLF and lone CR become LF.
inline std::string universal(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

inline std::string replaceAll(std::string s, std::string_view from, std::string_view to) {
    if (from.empty()) return s;
    std::string out;
    std::size_t pos = 0;
    for (std::size_t hit; (hit = s.find(from, pos)) != std::string::npos; pos = hit + from.size()) {
        out.append(s, pos, hit - pos);
        out.append(to);
    }
    out.append(s, pos, std::string::npos);
    return out;
}

// str.split("\n")
inline std::vector<std::string> splitNl(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == '\n') {
            out.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    return out;
}

// bytes.decode("utf-8", "replace"): each invalid byte becomes U+FFFD.
inline std::string decodeReplace(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        int len = c < 0x80 ? 1 : (c >= 0xC2 && c <= 0xDF) ? 2 : (c >= 0xE0 && c <= 0xEF) ? 3 : (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
        bool ok = len > 0 && i + len <= s.size();
        for (int k = 1; ok && k < len; ++k) ok = (static_cast<unsigned char>(s[i + k]) & 0xC0) == 0x80;
        if (ok && len == 3) {
            const auto c1 = static_cast<unsigned char>(s[i + 1]);
            ok = !(c == 0xE0 && c1 < 0xA0) && !(c == 0xED && c1 >= 0xA0);
        }
        if (ok && len == 4) {
            const auto c1 = static_cast<unsigned char>(s[i + 1]);
            ok = !(c == 0xF0 && c1 < 0x90) && !(c == 0xF4 && c1 >= 0x90);
        }
        if (ok) {
            out.append(s.substr(i, static_cast<std::size_t>(len)));
            i += static_cast<std::size_t>(len);
        } else {
            out.append("\xEF\xBF\xBD");
            ++i;
        }
    }
    return out;
}

// shlex.split(s) (posix, comments off, whitespace split). Throws std::runtime_error with shlex's messages.
inline std::vector<std::string> shlexSplit(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    bool have = false;
    std::size_t i = 0;
    const std::string_view wsChars = " \t\r\n";
    while (i < s.size()) {
        const char c = s[i];
        if (wsChars.find(c) != std::string_view::npos) {
            if (have) out.push_back(cur);
            cur.clear();
            have = false;
            ++i;
        } else if (c == '\\') {
            if (i + 1 >= s.size()) throw std::runtime_error("No escaped character");
            cur.push_back(s[i + 1]);
            have = true;
            i += 2;
        } else if (c == '\'') {
            const auto end = s.find('\'', i + 1);
            if (end == std::string_view::npos) throw std::runtime_error("No closing quotation");
            cur.append(s.substr(i + 1, end - i - 1));
            have = true;
            i = end + 1;
        } else if (c == '"') {
            std::size_t j = i + 1;
            bool closed = false;
            while (j < s.size()) {
                if (s[j] == '"') {
                    closed = true;
                    break;
                }
                // shlex (posix): inside double quotes only \\ and \" are escapes; other backslashes stay.
                if (s[j] == '\\' && j + 1 < s.size() && (s[j + 1] == '\\' || s[j + 1] == '"')) {
                    cur.push_back(s[j + 1]);
                    j += 2;
                    continue;
                }
                if (s[j] == '\\' && j + 1 >= s.size()) throw std::runtime_error("No escaped character");
                cur.push_back(s[j]);
                ++j;
            }
            if (!closed) throw std::runtime_error("No closing quotation");
            have = true;
            i = j + 1;
        } else {
            cur.push_back(c);
            have = true;
            ++i;
        }
    }
    if (have) out.push_back(cur);
    return out;
}

// " ".join(parts)
inline std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

inline std::string jsonEscape(std::string_view s) {
    std::string out = "\"";
    for (char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    static const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(hex[c >> 4]);
                    out.push_back(hex[c & 15]);
                } else {
                    out.push_back(ch);
                }
        }
    }
    return out + "\"";
}

// ---------------------------------------------------------------------------------------------- jobs

struct JobResult {
    int exit = -1;
    bool timeout = false;
    bool startFailed = false;
    std::string rcText;  // what the driver recorded (an integer, or CMake's timeout or start-failure text)
    std::string out;     // stdout bytes
    std::string err;     // stderr bytes
};

class Jobs {
public:
    // Takes `--work DIR` and `--round N` out of args (both optional; without --work no program can be run).
    static Jobs fromArgs(std::vector<std::string>& args) {
        Jobs j;
        std::vector<std::string> rest;
        for (std::size_t i = 0; i < args.size(); ++i) {
            if (args[i] == "--work" && i + 1 < args.size()) {
                j.work_ = pathFromUtf8(args[++i]);
            } else if (args[i] == "--round" && i + 1 < args.size()) {
                j.round_ = std::atoi(args[++i].c_str());
            } else {
                rest.push_back(args[i]);
            }
        }
        args = rest;
        return j;
    }
    bool enabled() const { return !work_.empty(); }
    const fs::path& work() const { return work_; }
    bool pending() const { return !queue_.empty(); }

    // A scratch folder under <work>/scratch/; `fresh` is true when it did not exist yet.
    fs::path scratch(std::string_view name, bool* fresh = nullptr) const {
        const fs::path p = work_ / "scratch" / std::string(name);
        std::error_code ec;
        const bool existed = fs::exists(p, ec);
        if (!existed) fs::create_directories(p, ec);
        if (fresh) *fresh = !existed;
        return p;
    }

    bool has(std::string_view id) const {
        std::error_code ec;
        return enabled() && fs::exists(resultPath(id, ".rc"), ec);
    }

    // The result of job `id`, or nullopt after queueing it (cwd must exist; stdinText is fed when hasStdin).
    std::optional<JobResult> get(std::string_view id, const fs::path& cwd, const std::vector<std::string>& argv,
                                 int timeoutSeconds = 300, const std::string* stdinText = nullptr) {
        if (!enabled()) {
            missingDriver_ = true;
            return std::nullopt;
        }
        if (has(id)) {
            JobResult r;
            r.rcText = trim(readBytes(resultPath(id, ".rc")));
            r.out = readBytes(resultPath(id, ".out"));
            r.err = readBytes(resultPath(id, ".err"));
            const auto parsed = py::parseInt(r.rcText);
            if (parsed && r.rcText.find_first_not_of("-0123456789") == std::string::npos) {
                r.exit = static_cast<int>(*parsed);
            } else if (r.rcText.find("timeout") != std::string::npos) {
                r.timeout = true;
            } else {
                r.startFailed = true;
            }
            return r;
        }
        for (const auto& q : queue_)
            if (q.id == id) return std::nullopt;
        Queued q{std::string(id), cwd, argv, timeoutSeconds, {}};
        if (stdinText) {
            q.stdinFile = work_ / ("round-" + std::to_string(round_)) / (std::string(id) + ".in");
            writeBytes(q.stdinFile, *stdinText);
        }
        queue_.push_back(std::move(q));
        return std::nullopt;
    }

    bool missingDriver() const { return missingDriver_; }

    // Writes the jobs file. Returns kExitJobsPending.
    int flush() const {
        std::string json = "{\"jobs\": [";
        for (std::size_t i = 0; i < queue_.size(); ++i) {
            const auto& q = queue_[i];
            json += i ? ",\n  " : "\n  ";
            json += "{\"id\": " + jsonEscape(q.id) + ", \"cwd\": " + jsonEscape(utf8(q.cwd)) + ", \"stdin\": " +
                    jsonEscape(q.stdinFile.empty() ? std::string() : utf8(q.stdinFile)) +
                    ", \"timeout\": " + std::to_string(q.timeout) + ", \"argv\": [";
            for (std::size_t k = 0; k < q.argv.size(); ++k) json += (k ? ", " : "") + jsonEscape(q.argv[k]);
            json += "]}";
        }
        json += "\n]}\n";
        writeBytes(work_ / ("round-" + std::to_string(round_)) / "jobs.json", json);
        return kExitJobsPending;
    }

private:
    struct Queued {
        std::string id;
        fs::path cwd;
        std::vector<std::string> argv;
        int timeout = 300;
        fs::path stdinFile;
    };
    fs::path resultPath(std::string_view id, std::string_view ext) const {
        return work_ / "results" / (std::string(id) + std::string(ext));
    }
    fs::path work_;
    int round_ = 0;
    std::vector<Queued> queue_;
    bool missingDriver_ = false;
};

// Copies a folder tree (shutil.copytree); returns false when the source is not a folder.
inline bool copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    if (!fs::is_directory(from, ec)) return false;
    fs::create_directories(to, ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    return !ec;
}

}  // namespace mg::repo_check::r277
