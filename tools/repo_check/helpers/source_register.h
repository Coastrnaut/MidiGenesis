#pragma once
// The one reader of the research source register (MG-850; two record files since MG-1113 amendment 001).
// Header-only and standard C++20, so checks and tests outside this tool can include it too.
//
// The folder tools/repo_check/data/research/register/ holds:
//   header.json         schema version, access date, description, and the last commit with one file per record
//   excluded.json       candidates that were not taken
//   sources.jsonl       one source per line:  {"id": "S001", ...}
//   feature-map.jsonl   one feature per line: {"id": "MG-137", "sources": [...], "rationale": ...}
// The records of a file are sorted by the number in their id.
//
// readRecords() collects every problem of the two files with its line number; the source-register check prints them all.
// loadRegister() is for every other check: it refuses a register with any problem (nullopt, the first one in *error),
// and otherwise returns {<header keys>, "sources": [...], "feature_map": {"MG-137": {...}}, "excluded": [...]}.
// Its path may be the research folder, the register folder, or a single sources.json of the same shape, which the
// planted trees of several checks use.
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "helpers/py_json.h"

namespace mg::repo_check::sreg {

namespace fs = std::filesystem;

inline std::string nativeStr(const fs::path& p) {
    fs::path q = p;
    q.make_preferred();
    const auto u8 = q.u8string();
    return std::string(u8.begin(), u8.end());
}

// repr() of a Windows path string as Python prints it inside OSError messages.
inline std::string pathRepr(const fs::path& p) { return py::reprString(nativeStr(p)); }

// ---- the two record files ----

struct RecordFile {
    const char* name;       // the file
    const char* oldFolder;  // the folder it replaced
    const char* prefix;     // of every id
};
inline constexpr RecordFile kSources{"sources.jsonl", "sources/", "S"};
inline constexpr RecordFile kFeatures{"feature-map.jsonl", "feature-map/", "MG-"};

struct Record {
    std::string id;
    long long line = 0;
    py::Value value;  // the whole record, "id" included
};
struct Problem {
    std::string rule, detail;
};
struct Records {
    std::vector<Record> sources, features;
    std::vector<Problem> problems;
};

using Files = std::map<std::string, std::string>;  // path below the register folder -> bytes

inline Files readFiles(const fs::path& dir) {
    Files out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::ifstream in(it->path(), std::ios::binary);
        const auto rel = it->path().lexically_relative(dir).generic_u8string();
        out[std::string(rel.begin(), rel.end())] = std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    return out;
}

// The number of an id: the prefix, then 3 digits, or 4 that do not start with 0. -1 for anything else.
inline int idNumber(std::string_view id, std::string_view prefix) {
    if (!py::startsWith(id, prefix)) return -1;
    const std::string_view digits = id.substr(prefix.size());
    if (digits.size() < 3 || digits.size() > 4 || (digits.size() == 4 && digits[0] == '0')) return -1;
    int n = 0;
    for (const char c : digits) {
        if (c < '0' || c > '9') return -1;
        n = n * 10 + (c - '0');
    }
    return n;
}

// A line that git writes into a file with a merge conflict.
inline bool isMergeMarker(std::string_view line) {
    for (const char* mark : {"<<<<<<<", "=======", ">>>>>>>", "|||||||"})
        if (py::startsWith(line, mark)) return line.size() == 7 || line[7] == ' ';
    return false;
}

// The first byte sequence that is not UTF-8, in Python's words; empty when the text is good.
inline std::string utf8Error(std::string_view raw) {
    for (std::size_t i = 0; i < raw.size();) {
        const unsigned char c = static_cast<unsigned char>(raw[i]);
        const int n = c < 0x80 ? 0 : (c >> 5) == 0x6 && c >= 0xC2 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E && c <= 0xF4 ? 3 : -1;
        static const char* hex = "0123456789abcdef";
        const std::string where = std::string("'utf-8' codec can't decode byte 0x") + hex[c >> 4] + hex[c & 15] +
                                  " in position " + std::to_string(i);
        if (n < 0) return where + ": invalid start byte";
        for (int k = 1; k <= n; ++k) {
            const std::size_t at = i + static_cast<std::size_t>(k);
            if (at >= raw.size()) return where + ": unexpected end of data";
            if ((static_cast<unsigned char>(raw[at]) >> 6) != 2) return where + ": invalid continuation byte";
        }
        i += static_cast<std::size_t>(n) + 1;
    }
    return {};
}

// A JSON error text "MSG: line L column C (char P)" in its parts.
struct JsonError {
    std::string msg;
    long long line = 0, column = 0;
};
inline JsonError splitJsonError(const std::string& text) {
    const auto at = text.rfind(": line ");
    if (at == std::string::npos) return {text, 0, 0};
    JsonError e{text.substr(0, at), 0, 0};
    e.line = std::atoll(text.c_str() + at + 7);
    if (const auto col = text.find(" column ", at); col != std::string::npos) e.column = std::atoll(text.c_str() + col + 8);
    return e;
}

// Reads one record file. Bad lines are reported and left out.
inline std::vector<Record> readRecordFile(const RecordFile& file, const std::string& text, std::vector<Problem>* problems) {
    std::vector<Record> out;
    std::map<std::string, long long> lineOf;
    const std::string name = file.name;
    if (text.empty()) problems->push_back({"sources.no_records", name + " is empty (the register has records in both files)"});
    long long n = 0;
    for (std::size_t start = 0; start < text.size();) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        std::string_view line = std::string_view(text).substr(start, end - start);
        start = end + 1;
        ++n;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        const std::string where = name + " line " + std::to_string(n);
        if (py::strip(line).empty()) {
            problems->push_back({"sources.blank_line", where});
            continue;
        }
        if (isMergeMarker(line)) {
            problems->push_back({"sources.conflict_marker", where});
            continue;
        }
        if (const std::string bad = utf8Error(line); !bad.empty()) {
            problems->push_back({"sources.parse_error", where + ": " + bad});
            continue;
        }
        std::string err;
        auto value = py::loads(line, &err);
        if (!value) {
            const JsonError e = splitJsonError(err);
            problems->push_back({"sources.parse_error", where + ": " + e.msg + " at column " + std::to_string(e.column)});
            continue;
        }
        const py::Value* id = value->isObj() ? value->find("id") : nullptr;
        const int number = id && id->isStr() ? idNumber(id->str(), file.prefix) : -1;
        if (number < 0) {
            problems->push_back({"sources.bad_record", where + ": expected an object whose \"id\" is " + file.prefix +
                                                           " and 3 or 4 digits"});
            continue;
        }
        const std::string key = id->str();
        if (const auto seen = lineOf.find(key); seen != lineOf.end()) {
            problems->push_back({"sources.duplicate_id", key + " at " + name + " lines " + std::to_string(seen->second) +
                                                             " and " + std::to_string(n)});
            continue;
        }
        if (!out.empty() && number <= idNumber(out.back().id, file.prefix))
            problems->push_back({"sources.wrong_order",
                                 where + ": " + key + " comes after " + out.back().id + " (records are sorted by number)"});
        lineOf[key] = n;
        out.push_back({key, n, std::move(*value)});
    }
    if (!text.empty() && text.back() != '\n')
        problems->push_back({"sources.no_final_newline", name + " ends without a line end (the next record would join the last one)"});
    return out;
}

inline Records readRecords(const Files& files) {
    Records out;
    for (const RecordFile* file : {&kSources, &kFeatures}) {
        for (const auto& [path, bytes] : files)
            if (py::startsWith(path, file->oldFolder)) {
                out.problems.push_back({"sources.old_folder", std::string(file->oldFolder) + " holds files again (" + path +
                                                                  "); its records belong in " + file->name});
                break;
            }
        const auto text = files.find(file->name);
        if (text == files.end()) {
            out.problems.push_back({"sources.missing_file", std::string(file->name) + " is missing"});
            continue;
        }
        (file == &kSources ? out.sources : out.features) = readRecordFile(*file, text->second, &out.problems);
    }
    return out;
}

// ---- the register as one value ----

inline std::optional<py::Value> parseFile(const fs::path& p, std::string* error) {
    const auto text = py::readText(p);
    if (!text) {
        if (error) *error = "[Errno 2] No such file or directory: " + pathRepr(p);
        return std::nullopt;
    }
    std::string err;
    auto v = py::loads(*text, &err);
    if (!v && error) *error = err;
    return v;
}

inline std::optional<py::Value> fromDir(const fs::path& dir, std::string* error) {
    auto out = parseFile(dir / "header.json", error);
    if (!out) return std::nullopt;
    Records records = readRecords(readFiles(dir));
    if (!records.problems.empty()) {
        const Problem& first = records.problems.front();
        if (error) *error = first.rule + ": " + first.detail + " (all problems: mg_repo_check source-register)";
        return std::nullopt;
    }
    py::Value sources = py::Value::array();
    for (auto& r : records.sources) sources.push(std::move(r.value));
    py::Value features = py::Value::object();
    for (auto& r : records.features) {
        r.value.erase("id");
        features.set(r.id, std::move(r.value));
    }
    py::Value excluded = py::Value::array();
    std::error_code ec;
    if (fs::exists(dir / "excluded.json", ec)) {
        auto v = parseFile(dir / "excluded.json", error);
        if (!v) return std::nullopt;
        excluded = std::move(*v);
    }
    if (!out->isObj()) out = py::Value::object();
    out->set("sources", std::move(sources));
    out->set("feature_map", std::move(features));
    out->set("excluded", std::move(excluded));
    return out;
}

inline std::optional<py::Value> loadRegister(fs::path p, std::string* error) {
    std::error_code ec;
    if (fs::is_directory(p, ec) && fs::is_directory(p / "register", ec)) p = p / "register";
    if (fs::is_directory(p, ec) && fs::exists(p / "header.json", ec)) return fromDir(p, error);
    if (fs::is_directory(p, ec)) p = p / "sources.json";
    if (p.filename() == "sources.json" && !fs::exists(p, ec) && fs::is_directory(p.parent_path() / "register", ec))
        return fromDir(p.parent_path() / "register", error);
    return parseFile(p, error);
}

// The "sources" list for the checks that only read the entries (provider-privacy, evaluation-protocol;
// MG-854 merged MG-851's gov::loadSources reader into this one). Throws std::runtime_error with the Python-style text.
inline std::vector<py::Value> loadSources(const fs::path& p) {
    std::string err;
    const auto reg = loadRegister(p, &err);
    if (!reg) throw std::runtime_error(err);
    const py::Value* s = reg->isObj() ? reg->find("sources") : nullptr;
    return s && s->isArr() ? s->items() : std::vector<py::Value>{};
}

// The single-file form (sources.json) that planted trees use.
inline std::string legacyText(const py::Value& reg) { return py::dumps(reg, 2, false); }

}  // namespace mg::repo_check::sreg
